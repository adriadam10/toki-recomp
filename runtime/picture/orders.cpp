// SPDX-License-Identifier: GPL-3.0-only
// The game's drawing orders: what its instructions listed in tools/translate/drawing.txt call instead of writing to the
// board. An order names its square, colour or piece the way the game counts them: by its place in the board's memory, which
// is not here; another part of it is a mistake in the list, and stops the program.
#include "board.h"

#include <cstdio>

namespace toki::native {

namespace {

constexpr uint32_t kPieces = 0x6D800, kColours = 0x6E000, kBack = 0x6E800, kFront = 0x6F000, kText = 0x6F800;

Picture &Pic() {
    return Board::Current().picture;
}

// The picture to draw on, `later` cycles from now: this one, or the next if this one has ended
Picture &Drawn(const Cpu &c, unsigned later) {
    Board &board = Board::Current();
    board.EndPicture(c, later);
    return board.picture;
}

unsigned Number(const Cpu &c, uint32_t at, uint32_t first) {
    at &= 0xFFFFFF;
    if (at - first >= 0x800 || at & 1) {
        Fatal(c, "a drawing order outside its part of the picture", at);
    }
    return (at - first) / 2;
}

void Put(Square &square, uint32_t value) {
    square = {static_cast<uint16_t>(value & 0xFFF), static_cast<uint8_t>(value >> 12 & 15)};
}

} // namespace

void DrawText(Cpu &c, uint32_t at, uint32_t value, unsigned later) { Put(Drawn(c, later).text[Number(c, at, kText)], value); }
void DrawBack(Cpu &c, uint32_t at, uint32_t value, unsigned later) { Put(Drawn(c, later).back[Number(c, at, kBack)], value); }
void DrawFront(Cpu &c, uint32_t at, uint32_t value, unsigned later) { Put(Drawn(c, later).front[Number(c, at, kFront)], value); }
// The game has orders of colour whose pointer it forgets to set (20F1C on, the lightning of the fifth stage, past a point of the
// map): it holds what the routine before left, anywhere, and what is there takes the value. In the program, nothing does.
void DrawColour(Cpu &c, uint32_t at, uint32_t value, unsigned later) {
    at &= 0xFFFFFF;
    if (at >= kText && at < kText + 0x800) {
        DrawText(c, at, value, later);
    } else if (at >= kFront) {
        DrawFront(c, at, value, later);
    } else if (at >= kBack) {
        DrawBack(c, at, value, later);
    } else if (at >= kColours) {
        Drawn(c, later).colours[Number(c, at, kColours)] = static_cast<uint16_t>(value);
    } else if (at >= kPieces) {
        DrawPiece(c, at, value, later);
    } else if (at >= kRamStart) {
        W16(c, at, value);
    }
}

uint32_t ReadText(Cpu &c, uint32_t at) {
    const Square &square = Pic().text[Number(c, at, kText)];
    return static_cast<uint32_t>(square.palette << 12 | square.drawing);
}
uint32_t ReadColour(Cpu &c, uint32_t at) { return Pic().colours[Number(c, at, kColours)]; }

// A piece comes in four orders: how it goes, which drawing, across and down
void DrawPiece(Cpu &c, uint32_t at, uint32_t value, unsigned later) {
    if ((at & 0xFFFFFF) - kColours < 0x800) {
        return; // one more than there is room for: it is not shown
    }
    const unsigned n = Number(c, at, kPieces);
    Piece &piece = Drawn(c, later).pieces[n / 4];
    value &= 0xFFFF;
    switch (n % 4) {
    case 0:
        piece.dead = value == 0xFFFF;
        piece.mirrored = value & 0x100;
        piece.right = value >> 4 & 15;
        piece.down = value & 15;
        piece.link = value & 0xFE00;
        break;
    case 1:
        piece.drawing = static_cast<uint16_t>((piece.drawing & 0x1000) | (value & 0xFFF));
        piece.palette = static_cast<uint8_t>(value >> 12);
        break;
    case 2:
        piece.unused = value == 0xF000;
        piece.drawing = static_cast<uint16_t>((piece.drawing & 0xFFF) | (value >> 3 & 0x1000));
        piece.x = value & 0x1FF;
        break;
    default: piece.y = value & 0x1FF; break;
    }
}

uint32_t ReadPiece(Cpu &c, uint32_t at) {
    const unsigned n = Number(c, at, kPieces);
    const Piece &piece = Pic().pieces[n / 4];
    switch (n % 4) {
    case 0: return piece.link | static_cast<uint32_t>(piece.mirrored) << 8 | static_cast<uint32_t>(piece.right << 4) | piece.down;
    case 1: return static_cast<uint32_t>(piece.palette << 12 | (piece.drawing & 0xFFF));
    case 2: return piece.unused ? 0xF000 : static_cast<uint32_t>((piece.drawing & 0x1000) << 3 | piece.x);
    default: return static_cast<uint32_t>(piece.y);
    }
}

// Which background is behind, and whether the picture is upside down (a table for two players)
void DrawOrder(Cpu &c, uint32_t, uint32_t value, unsigned later) {
    View view = Pic().Now();
    view.backBehind = value & 0x100;
    view.upsideDown = !(value & 0x8000);
    Pic().Look(view, Board::Current().Line(c, later));
}

} // namespace toki::native

namespace toki {

namespace {
uint16_t Word(Cpu &c, uint32_t at) {
    return static_cast<uint16_t>(native::R16(c, at));
}
} // namespace

// Where the game works out what the picture looks from. These read its own variables and let its routine run on, so that
// its registers and its time come out as they always did; what it would have told the board goes nowhere.
bool RunHook(Cpu &c, uint32_t address) {
    // Some screens move it while the picture is being shown, so each change is seen from the line where the game made it: that
    // many cycles into its routine (and eight into the instruction), and the high part of a place sixteen after the low one.
    const auto slide = [&](uint16_t View::*place, unsigned to, unsigned later) {
        Board &board = Board::Current();
        View view = board.picture.Now();
        view.*place = static_cast<uint16_t>((view.*place & 0x100) | (to & 0xFF));
        board.picture.Look(view, board.Line(c, later + 8));
        view.*place = to & 0x1FF;
        board.picture.Look(view, board.Line(c, later + 24));
    };
    switch (address) {
    case 0x64C0: { // once a picture: the two backgrounds, from the game's cameras; theirs go up as they grow
        const unsigned upsideDown = !(Word(c, 0x60028) & 0x8000);
        slide(&View::backX, Word(c, 0x6099A) - upsideDown, 180);
        slide(&View::backY, 0x100u - Word(c, 0x6099E), 260);
        slide(&View::frontX, Word(c, 0x609A2), 340);
        slide(&View::frontY, 0x100u - Word(c, 0x609A6), 420);
        break;
    }
    case 0x6456: // when the program starts
        for (const auto place : {&View::backX, &View::backY, &View::frontX, &View::frontY}) {
            slide(place, 0x50, 0);
        }
        break;
    case 0x18466: { // a figure: a0 is the object, a6 where its pieces go
        // Now and then an object is left with the number of a figure that does not exist, whose place is an odd one: there the board
        // hangs for good (MAME too, at the same picture). Here that figure is not drawn, and the game goes on
        constexpr uint32_t kFigures = 0x48000;
        const uint32_t figure = native::R32(c, kFigures + native::S16(static_cast<uint32_t>(Word(c, c.a[0] + 4)) << 2));
        if (figure & 1) {
            static int said = 0;
            if (said++ < 20) {
                fprintf(stderr, "toki: a figure that does not exist, %04X, of the object at %06X: not drawn\n", Word(c, c.a[0] + 4), c.a[0]);
            }
            c.pc = native::R32(c, c.a[7]);
            c.a[7] += 4;
            c.Spend(100);
            return true;
        }
        [[fallthrough]];
    }
    case 0x190D0:
        Board::Current().picture.Own(c.a[0], Word(c, c.a[0] + 0x20), Word(c, c.a[0] + 0x22), ((c.a[6] & 0xFFFFFF) - 0x6D800) / 8);
        break;
    case 0x2565C: // the title: its big letters come in waving, a slide for each stretch of lines
        slide(&View::frontX, c.d[3] >> 16, 56);
        break;
    default: Fatal(c, "a hook with no native routine", address);
    }
    return false;
}

} // namespace toki
