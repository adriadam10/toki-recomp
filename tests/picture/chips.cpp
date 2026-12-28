// SPDX-License-Identifier: GPL-3.0-only
// The picture as the board's chips made it: what the native one is compared with (compare.sh). For the tests only.
//
// Built with the program translated without drawing.txt (generated-chips/), which goes on writing to the chips' memory.
// It reads that memory as reference.py does, and is checked against it; facts from MAME's src/mame/seibu/toki.cpp.
#include "native.h"
#include "board.h"

#include <algorithm>
#include <functional>

namespace toki {

namespace {

constexpr unsigned kRegisters = 0x30;
using Registers = std::array<uint16_t, kRegisters>;
Registers g_now{};
std::array<Registers, 258> g_lines{};     // as each line found them
std::array<uint16_t, 0x400> g_sprites{};  // the list, copied as the picture starts
constexpr uint32_t kChips = 0x6D800;
std::array<uint8_t, 0x70000 - kChips> g_ended{}; // their memory as the picture ended

unsigned Word(uint32_t at) {
    return static_cast<unsigned>(g_ended[at - kChips] << 8 | g_ended[at - kChips + 1]);
}

void Put(Cpu &c, uint32_t at, uint32_t value, unsigned later) {
    Board::Current().EndPicture(c, later);
    native::W16(c, at, value);
}

} // namespace

bool RunHook(Cpu &, uint32_t) {
    return false;
}

namespace native {
// The memory is written as the game does; the only thing to know is when, because a picture ends at its cycle
void DrawText(Cpu &c, uint32_t at, uint32_t value, unsigned later) { Put(c, at, value, later); }
void DrawBack(Cpu &c, uint32_t at, uint32_t value, unsigned later) { Put(c, at, value, later); }
void DrawFront(Cpu &c, uint32_t at, uint32_t value, unsigned later) { Put(c, at, value, later); }
void DrawColour(Cpu &c, uint32_t at, uint32_t value, unsigned later) { Put(c, at, value, later); }
void DrawPiece(Cpu &c, uint32_t at, uint32_t value, unsigned later) { Put(c, at, value, later); }
void DrawOrder(Cpu &c, uint32_t at, uint32_t value, unsigned later) { Put(c, at, value, later); }
} // namespace native

std::vector<uint16_t> ChipsRegisters() {
    return {g_now.begin(), g_now.end()};
}

bool ChipsMoved() {
    return std::adjacent_find(g_lines.begin() + 16, g_lines.begin() + 240, std::not_equal_to<>()) != g_lines.begin() + 240;
}

std::vector<uint8_t> ChipsMemory() {
    const auto &ram = Board::Current().ram;
    std::vector<uint8_t> out(ram.begin(), ram.end());
    std::copy(g_ended.begin(), g_ended.end(), out.begin() + (kChips - kRamStart));
    for (size_t n = 0; n < g_sprites.size(); n++) {
        out[0xD800 + n * 2] = static_cast<uint8_t>(g_sprites[n] >> 8);
        out[0xD801 + n * 2] = static_cast<uint8_t>(g_sprites[n]);
    }
    return out;
}

void ChipsWrite(Cpu &c, unsigned number, uint16_t value) {
    g_now[number] = value;
    for (size_t line = static_cast<size_t>(Board::Current().Line(c, 8)); line < g_lines.size(); line++) {
        g_lines[line][number] = value;
    }
}

void Picture::Begin() {
    for (size_t n = 0; n < g_sprites.size(); n++) {
        g_sprites[n] = static_cast<uint16_t>(Word(static_cast<uint32_t>(0x6D800 + n * 2)));
    }
    g_lines.fill(g_now);
}

void Picture::End() {
    const auto &ram = Board::Current().ram;
    std::copy(ram.begin() + (kChips - kRamStart), ram.end(), g_ended.begin());
}

void Picture::Compose(const Drawings &drawings, uint32_t *out) const {
    static std::array<std::array<uint16_t, 256>, 256> screen;
    for (unsigned y = 16; y < 240; y++) {
        const Registers &r = g_lines[y];
        for (unsigned pass = 0; pass < 2; pass++) {
            const bool first = ((r[0x28] & 0x100) != 0) == (pass == 0); // the background, or the foreground
            const unsigned at = first ? 0 : 16;
            const unsigned sx = (r[at + 6] & 0x7Fu) << 1 | (r[at + 6] & 0x80u) >> 7 | (r[at + 5] & 0x10u) << 4;
            const unsigned sy = ((r[at + 13] & 0x10u) << 4) + ((r[at + 14] & 0x7Fu) << 1) + ((r[at + 14] & 0x80u) >> 7);
            for (unsigned x = 0; x < 256; x++) {
                const unsigned px = (x + sx) & 511, py = (y + sy) & 511;
                const unsigned word = Word((first ? 0x6E800 : 0x6F000) + (py / 16 * 32 + px / 16) * 2);
                const uint8_t *tile = first ? drawings.Back(word & 0xFFF) : drawings.Front(word & 0xFFF);
                const uint8_t dot = tile[py % 16 * 16 + px % 16];
                if (pass == 0 || dot != 15) {
                    screen[y][x] = static_cast<uint16_t>((first ? 0x200 : 0x300) + (word >> 12) * 16 + dot);
                }
            }
        }
    }
    for (int n = 0x3FC; n >= 0; n -= 4) {
        const uint16_t *w = &g_sprites[static_cast<size_t>(n)];
        if (w[2] == 0xF000 || w[0] == 0xFFFF) {
            continue;
        }
        int x = (w[2] + (w[0] & 0xF0)) & 0x1FF, y = (w[3] + ((w[0] & 0xF) << 4)) & 0x1FF;
        x -= x > 256 ? 512 : 0;
        y -= y > 256 ? 512 : 0;
        const uint8_t *tile = drawings.Figure((w[1] & 0xFFFu) + ((w[2] & 0x8000u) >> 3));
        for (int dy = 0; dy < 16; dy++) {
            for (int dx = 0; dx < 16; dx++) {
                const uint8_t dot = tile[dy * 16 + (w[0] & 0x100 ? 15 - dx : dx)];
                if (dot != 15 && x + dx >= 0 && x + dx < 256 && y + dy >= 0 && y + dy < 256) {
                    screen[static_cast<size_t>(y + dy)][static_cast<size_t>(x + dx)] = static_cast<uint16_t>((w[1] >> 12) * 16 + dot);
                }
            }
        }
    }
    for (unsigned y = 16; y < 240; y++) {
        for (unsigned x = 0; x < 256; x++) {
            const unsigned word = Word(0x6F800 + (y / 8 * 32 + x / 8) * 2);
            const uint8_t dot = drawings.Letter(word & 0xFFF)[y % 8 * 8 + x % 8];
            if (dot != 15) {
                screen[y][x] = static_cast<uint16_t>(0x100 + (word >> 12) * 16 + dot);
            }
        }
    }
    const bool turned = !(g_lines[16][0x28] & 0x8000);
    for (unsigned y = 0; y < 224; y++) {
        for (unsigned x = 0; x < 256; x++) {
            const unsigned colour = Word(0x6E000 + (turned ? screen[239 - y][255 - x] : screen[16 + y][x]) * 2u);
            out[y * 256 + x] = 0xFF000000u | (colour & 15) * 17 << 16 | (colour >> 4 & 15) * 17 << 8 | (colour >> 8 & 15) * 17;
        }
    }
}

} // namespace toki
