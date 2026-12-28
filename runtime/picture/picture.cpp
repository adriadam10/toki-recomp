// SPDX-License-Identifier: GPL-3.0-only
#include "picture.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace toki {

namespace {

constexpr uint8_t kClear = 15; // the dot that lets what is behind through
constexpr uint16_t kTextColours = 0x100, kBackColours = 0x200, kFrontColours = 0x300;
constexpr uint16_t kNothing = 0x400; // not a colour: black
constexpr int kJump = 32; // what moves by more dots than these from a picture to the next has not moved: it is somewhere else

// One of the two backgrounds, and where its level is in the program: 128 x 16 screens of 16 x 16 squares
struct Ground {
    uint32_t screens, squares;
    uint16_t colours;
};
constexpr Ground kBackGround = {0x22752, 0x2C000, kBackColours}, kFrontGround = {0x22F52, 0x40000, kFrontColours};

Square InLevel(const uint8_t *program, const Ground &ground, unsigned x, unsigned y) {
    const unsigned screen = program[ground.screens + (x >> 8 & 127) + (y >> 8 & 15) * 128];
    const uint8_t *at = program + ground.squares + screen * 512 + ((y >> 4 & 15) * 16 + (x >> 4 & 15)) * 2;
    return {static_cast<uint16_t>((at[0] & 15) << 8 | at[1]), static_cast<uint8_t>(at[0] >> 4)};
}

// The place in the level nearest to `near` that is seen from `place`, which goes round every 512 dots
unsigned Whole(unsigned near, unsigned place) {
    const unsigned apart = (place - near) & 511;
    return near + apart - (apart & 256 ? 512 : 0);
}

unsigned Down(uint16_t camera) {
    return 0u - (camera + 0x100u); // (the game's cameras go up as they grow)
}

// One line of a background, `count` dots of it: the squares are asked for by their place, x and y in dots
template <typename Get, typename Look>
void Line(uint16_t *out, int count, Get square_at, Look drawing, uint16_t colours, unsigned x, unsigned y) {
    for (int at = 0; at < count;) {
        const Square square = square_at(x, y);
        const uint8_t *dots = drawing(square.drawing) + (y & 15) * 16;
        const uint16_t first = static_cast<uint16_t>(colours + square.palette * 16);
        for (unsigned dot = x & 15; dot < 16 && at < count; dot++, at++, x++) {
            out[at] = first + dots[dot];
        }
    }
}

// A dot of the game's, cut in Fine x Fine
template <int Fine>
void Dot(uint16_t *at, int across, uint16_t colour) {
    for (int y = 0; y < Fine; y++, at += across) {
        std::fill_n(at, Fine, colour);
    }
}

// A piece, `still` 1/Fine of a dot before its place
template <int Side, int Fine>
void Place(uint16_t *out, const Drawings &drawings, const Piece &piece, const std::array<int, 2> &still) {
    constexpr int kAcross = (kWidth + 2 * Side) * Fine, kTall = kHeight * Fine;
    // (places go round: the ones past the right side are at the left)
    const auto wrap = [](int v, int last) { return (v &= 511) > last ? v - 512 : v; };
    const int left = wrap(piece.x + piece.right * 16, Side ? kWidth + 64 : kWidth) + Side, top = wrap(piece.y + piece.down * 16, 256) - kFirstLine;
    const int atX = left * Fine - still[0], atY = top * Fine - still[1];
    const uint8_t *dots = drawings.Figure(piece.drawing);
    for (int y = std::max(0, -atY); y < 16 * Fine && atY + y < kTall; y++) {
        for (int x = std::max(0, -atX); x < 16 * Fine && atX + x < kAcross; x++) {
            const uint8_t dot = dots[y / Fine * 16 + (piece.mirrored ? 15 - x / Fine : x / Fine)];
            if (dot != kClear) {
                out[(atY + y) * kAcross + atX + x] = static_cast<uint16_t>(piece.palette * 16 + dot);
            }
        }
    }
}

} // namespace

void Picture::Begin() {
    m_shown = m_next;
    m_lastFigures.swap(m_shownFigures);
    m_shownFigures = m_nextFigures;
    m_lastLines = m_lines;
    m_lines.fill(m_now);
}

void Picture::End() {
    m_text = text;
    m_back = back;
    m_front = front;
    m_colours = colours;
    m_next = pieces;
    m_nextFigures = m_figures;
}

void Picture::Own(uint32_t object, int x, int y, unsigned first) {
    if (!m_figures.empty() && first <= m_figures.back().first) {
        // (the list starts again)
        std::erase_if(m_figures, [&](const Figure &f) { return f.first >= first; });
    }
    m_figures.push_back({object, static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<uint16_t>(first)});
}

void Picture::Look(const View &view, int line) {
    m_now = view;
    for (int at = std::max(0, line - kFirstLine); at < kHeight; at++) {
        m_lines[at] = view;
    }
}

// Whether what is on the screen is the level, but for a few squares: the game changes some, and draws the ones that come in late
bool Picture::Shows(const Level &level) const {
    const View &view = m_lines[kHeight / 2];
    const auto apart = [&](const std::array<Square, 1024> &map, const Ground &ground, unsigned x, unsigned y) {
        int count = 0;
        for (unsigned down = 16; down < 240; down += 16) {
            for (unsigned right = 0; right < kWidth; right += 16) {
                const unsigned atX = x + right, atY = y + down;
                const Square &here = map[(atY >> 4 & 31) * 32 + (atX >> 4 & 31)];
                const Square there = InLevel(level.program, ground, atX, atY);
                count += here.drawing != there.drawing || here.palette != there.palette;
            }
        }
        return count;
    };
    constexpr int kFew = 14 * 16 / 8;
    return apart(m_back, kBackGround, Whole(level.backX, view.backX), Whole(Down(level.backY), view.backY)) <= kFew &&
           apart(m_front, kFrontGround, Whole(level.frontX, view.frontX), Whole(Down(level.frontY), view.frontY)) <= kFew;
}

template <int Side, int Fine>
void Picture::Draw(const Drawings &drawings, const Level *level, float part, uint32_t *out) const {
    constexpr int kWide = kWidth + 2 * Side, kAcross = kWide * Fine, kTall = kHeight * Fine;
    static thread_local std::vector<uint16_t> dots; // colour numbers
    dots.assign(static_cast<size_t>(kAcross) * kTall, kNothing);

    // Where a background is seen from, in 1/Fine of a dot: on its way from the last picture, unless it has jumped
    const auto between = [&](unsigned last, unsigned now) {
        const int moved = static_cast<int>(Whole(0, now - last));
        const float back = std::abs(moved) > kJump ? 0 : static_cast<float>(moved) * (1 - part) * Fine;
        return Fine == 1 ? 0 : static_cast<int>(std::lround(back));
    };
    // The level begins somewhere: next to it there are fewer columns at the left and more at the right. In 1/Fine of a dot
    int shift = 0;
    if (Side && level) {
        const auto left = [&](const View &view) {
            const int place = std::min(static_cast<int>(Whole(level->backX, view.backX)), static_cast<int>(Whole(level->frontX, view.frontX)));
            return std::clamp(place, 0, Side);
        };
        const int now = left(m_lines[kHeight / 2]), last = left(m_lastLines[kHeight / 2]);
        const float moved = std::abs(now - last) > kJump ? 0 : static_cast<float>(now - last) * (1 - part);
        shift = static_cast<int>(std::lround((static_cast<float>(Side - now) + moved) * Fine));
    }
    const int over = shift / Fine;
    struct Seen {
        unsigned x, y; // in dots, and what is left in 1/Fine
        unsigned restX, restY;
    };
    const auto seen = [&](unsigned last, unsigned now, unsigned lastY, unsigned nowY, unsigned line) {
        constexpr unsigned kFar = 4096; // (so that it is never below nothing: places go round before)
        const unsigned x = (now + kFar) * Fine - between(last, now) + shift, y = (nowY + kFar + kFirstLine) * Fine + line - between(lastY, nowY);
        return Seen{x / Fine - kFar, y / Fine - kFar, x % Fine, y % Fine};
    };
    std::array<uint16_t, kWide + 1> row; // a line of a background, in dots
    const auto ground = [&](bool isBack, int line, const Seen &at) {
        const auto &map = isBack ? m_back : m_front;
        const Ground &where = isBack ? kBackGround : kFrontGround;
        const auto drawing = [&](unsigned n) { return isBack ? drawings.Back(n) : drawings.Front(n); };
        const auto shown = [&](unsigned x, unsigned y) { return map[(y >> 4 & 31) * 32 + (x >> 4 & 31)]; };
        row.fill(kNothing);
        Line(&row[Side - over], kWidth + 1, shown, drawing, where.colours, at.x - over, at.y);
        if (Side && level) {
            const unsigned x = Whole(isBack ? level->backX : level->frontX, at.x);
            const unsigned y = Whole(Down(isBack ? level->backY : level->frontY), at.y - line) + line;
            const auto there = [&](unsigned atX, unsigned atY) { return InLevel(level->program, where, atX, atY); };
            Line(&row[0], Side - over, there, drawing, where.colours, x - Side, y);
            Line(&row[Side - over + kWidth], Side + over + 1, there, drawing, where.colours, x - over + kWidth, y);
        }
    };
    for (int behind = 1; behind >= 0; behind--) {
        unsigned lastX = ~0u, lastY = ~0u;
        for (int line = 0; line < kTall; line++) {
            const View &now = m_lines[line / Fine], &last = m_lastLines[line / Fine];
            const bool isBack = now.backBehind == (behind == 1);
            const Seen at = isBack ? seen(last.backX, now.backX, last.backY, now.backY, line) : seen(last.frontX, now.frontX, last.frontY, now.frontY, line);
            if (at.x != lastX || at.y != lastY) {
                ground(isBack, line / Fine, at);
                lastX = at.x, lastY = at.y;
            }
            uint16_t *to = &dots[static_cast<size_t>(line) * kAcross];
            const auto part_of = [&](int n, int from, int count) {
                if (behind || (row[n] & 15) != kClear) {
                    std::fill_n(to + from, count, row[n]);
                }
            };
            const int rest = static_cast<int>(at.restX); // (the first dot has begun before the side, and the last ends after the other)
            if (rest) {
                part_of(0, 0, Fine - rest);
                part_of(kWide, kAcross - rest, rest);
            }
            for (int n = rest ? 1 : 0, x = rest ? Fine - rest : 0; n < kWide; n++, x += Fine) {
                if (behind || (row[n] & 15) != kClear) {
                    std::array<uint16_t, Fine> whole;
                    whole.fill(row[n]);
                    std::memcpy(to + x, whole.data(), sizeof whole);
                }
            }
        }
    }
    // The first of the list stands in front
    std::array<std::array<int, 2>, kPieces> back_by; // how much each piece still has to go
    back_by.fill({shift, 0});
    if (Fine > 1) {
        for (size_t n = 0; n < m_shownFigures.size(); n++) {
            const Figure &now = m_shownFigures[n];
            const auto last = std::find_if(m_lastFigures.begin(), m_lastFigures.end(), [&](const Figure &f) { return f.object == now.object; });
            const int x = last == m_lastFigures.end() ? 0 : now.x - last->x, y = last == m_lastFigures.end() ? 0 : now.y - last->y;
            if (std::abs(x) > kJump || std::abs(y) > kJump) {
                continue; // (another object in its place)
            }
            const unsigned end = n + 1 < m_shownFigures.size() ? m_shownFigures[n + 1].first : kPieces;
            for (unsigned piece = now.first; piece < end && piece < kPieces; piece++) {
                back_by[piece] = {shift + static_cast<int>(std::lround(static_cast<float>(x) * (1 - part) * Fine)),
                                  static_cast<int>(std::lround(static_cast<float>(-y) * (1 - part) * Fine))};
            }
        }
    }
    for (unsigned n = kPieces; n-- > 0;) {
        if (!m_shown[n].dead && !m_shown[n].unused) {
            Place<Side, Fine>(dots.data(), drawings, m_shown[n], back_by[n]);
        }
    }
    for (int line = 0; line < kHeight; line++) {
        const int y = line + kFirstLine;
        for (int column = 0; column < 32; column++) {
            const Square &square = m_text[(y >> 3) * 32 + column];
            const uint8_t *letter = drawings.Letter(square.drawing) + (y & 7) * 8;
            for (int x = 0; x < 8; x++) {
                if (letter[x] != kClear) {
                    Dot<Fine>(&dots[static_cast<size_t>((line * kAcross + Side + column * 8 + x) * Fine)], kAcross,
                              static_cast<uint16_t>(kTextColours + square.palette * 16 + letter[x]));
                }
            }
        }
    }
    if (Side && !level) { // (no pieces in the black)
        for (int line = 0; line < kTall; line++) {
            uint16_t *at = &dots[static_cast<size_t>(line) * kAcross];
            std::fill_n(at, Side * Fine, kNothing);
            std::fill_n(at + (Side + kWidth) * Fine, Side * Fine, kNothing);
        }
    }
    std::array<uint32_t, kNothing + 1> seen_as;
    for (size_t n = 0; n < m_colours.size(); n++) {
        const uint32_t c = m_colours[n];
        seen_as[n] = 0xFF000000u | (c & 15) * 0x110000u | (c >> 4 & 15) * 0x1100u | (c >> 8 & 15) * 0x11u;
    }
    seen_as[kNothing] = 0xFF000000u;
    const bool upsideDown = m_lines[0].upsideDown;
    if (upsideDown) {
        std::reverse(dots.begin(), dots.end());
    }
    for (int line = 0; line < kTall; line += 1) {
        const uint16_t *from = &dots[static_cast<size_t>(line) * kAcross];
        uint32_t *to = out + static_cast<size_t>(line) * kAcross;
        if (line && !std::memcmp(from, from - kAcross, sizeof *from * kAcross)) { // (most of the lines between)
            std::memcpy(to, to - kAcross, sizeof *to * kAcross);
            continue;
        }
        for (int x = 0; x < kAcross; x++) {
            to[x] = seen_as[from[x]];
        }
    }
}

void Picture::Compose(const Drawings &drawings, uint32_t *out) const {
    Draw<0, 1>(drawings, nullptr, 1, out);
}

bool Picture::ComposeWide(const Drawings &drawings, const Level &level, uint32_t *out) const {
    const bool shows = Shows(level);
    Draw<kSide, 1>(drawings, shows ? &level : nullptr, 1, out);
    return shows;
}

void Picture::ComposeBetween(const Drawings &drawings, const Level *level, float part, uint32_t *out) const {
    if (level) {
        Draw<kSide, kFine>(drawings, Shows(*level) ? level : nullptr, part, out);
    } else {
        Draw<0, kFine>(drawings, nullptr, part, out);
    }
}

} // namespace toki
