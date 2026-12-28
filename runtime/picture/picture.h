// SPDX-License-Identifier: GPL-3.0-only
// The game's picture, as its drawing orders leave it: what is written, which map each background shows and from where, the
// pieces that stand in front. The game's instructions that drew on the board call the orders below (orders.cpp).
#pragma once

#include "timing.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace toki {

constexpr int kFirstLine = 16; // the game's coordinates start this many lines above the picture

// A square of a background or of the text: which drawing, in which of its sixteen palettes
struct Square {
    uint16_t drawing = 0;
    uint8_t palette = 0;
};

// One 16 x 16 piece of a figure
struct Piece {
    bool dead = false, unused = false; // the game's two ways of saying there is nothing here
    bool mirrored = false;
    uint16_t drawing = 0;
    uint8_t palette = 0;
    int16_t x = 0, y = 0;
    uint8_t right = 0, down = 0; // squares to move it by
    uint16_t link = 0;           // which part of a bigger figure it is: only the game reads it back
};

// A figure the game places: which of its objects it is, where on the screen, and the first of its pieces. The ones between two pictures
// of the game are drawn by moving it, whole
struct Figure {
    uint32_t object = 0;
    int16_t x = 0, y = 0;
    uint16_t first = 0;
};

// Where the picture looks from, line by line: the title's letters come in waving, each stretch of lines from its own place
struct View {
    uint16_t backX = 0, backY = 0, frontX = 0, frontY = 0;
    bool backBehind = false, upsideDown = false;
};

// The game's drawings, a byte a dot, as tools/rom/drawings.py leaves them
struct Drawings {
    explicit Drawings(std::vector<uint8_t> file);
    const uint8_t *Letter(unsigned n) const { return &m_file[(n % 4096) * 64]; }
    const uint8_t *Figure(unsigned n) const { return &m_file[kFigures + (n % 8192) * 256]; }
    const uint8_t *Back(unsigned n) const { return &m_file[kBack + (n % 4096) * 256]; }
    const uint8_t *Front(unsigned n) const { return &m_file[kFront + (n % 4096) * 256]; }

private:
    static constexpr size_t kFigures = 4096 * 64, kBack = kFigures + 8192 * 256, kFront = kBack + 4096 * 256,
                            kSize = kFront + 4096 * 256;
    std::vector<uint8_t> m_file;
};

// Where the level is and what it is made of, for the sides of a wide picture: the game only draws what its own screen shows
struct Level {
    const uint8_t *program = nullptr;
    uint16_t backX = 0, backY = 0, frontX = 0, frontY = 0; // the game's cameras
};

constexpr int kSide = 43; // columns more at each side: 342 of the cabinet's dots by 224 lines are 16:9

constexpr int kFine = 4; // the picture drawn between two of the game's has each of its dots cut in this many, to move by less than one

class Picture {
public:
    static constexpr unsigned kPieces = 256;

    // A new picture starts: the pieces shown in it are the ones placed when the last one ended
    void Begin();
    // It ends: what is drawn from now on is for the next
    void End();
    // From `line` of the game's coordinates down, the picture is seen from here
    void Look(const View &view, int line);
    const View &Now() const { return m_now; }
    // The pieces from `first` on are this object's
    void Own(uint32_t object, int x, int y, unsigned first);
    // What the player sees, 0xAARRGGBB
    void Compose(const Drawings &drawings, uint32_t *out) const;
    // The same with kSide columns more at each side. They are the level's when the screen is showing it, which is known by comparing
    // both; other screens (the title, the map, the records) have nothing there: they stay black, and this returns false
    bool ComposeWide(const Drawings &drawings, const Level &level, uint32_t *out) const;
    // The picture that is `part` of the way (0 to 1) from the last one to this one, for screens faster than the game: the backgrounds and
    // the figures on their way, the rest as it is now. kFine times as wide and as tall; `level`, for the wide one, or null
    void ComposeBetween(const Drawings &drawings, const Level *level, float part, uint32_t *out) const;

    // What the game draws on
    std::array<Square, 32 * 32> text{}, back{}, front{};
    std::array<uint16_t, 1024> colours{}; // 0xBGR: 256 for the figures, then the text, the back and the front
    std::array<Piece, kPieces> pieces{};

private:
    template <int Side, int Fine> void Draw(const Drawings &drawings, const Level *level, float part, uint32_t *out) const;
    bool Shows(const Level &level) const;

    // The same as the picture ended, which is what is seen
    std::array<Square, 32 * 32> m_text{}, m_back{}, m_front{};
    std::array<uint16_t, 1024> m_colours{};
    std::array<Piece, kPieces> m_shown{}, m_next{}; // (the pieces are seen a picture later)
    std::vector<Figure> m_figures, m_nextFigures, m_shownFigures, m_lastFigures; // being placed, for the next picture, in this one, in the last
    View m_now;
    std::array<View, kHeight> m_lines{}, m_lastLines{};
};

} // namespace toki
