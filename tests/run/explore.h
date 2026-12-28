// SPDX-License-Identifier: GPL-3.0-only
// What arcade/tests/run/explore.cpp has to know of this game. A stretch goes from an area (area.sh) to the end of its stage, with its boss.
#pragma once

#include "play.h"

#include <algorithm>
#include <iterator>
#include <random>
#include <tuple>

namespace toki::explore {

constexpr uint32_t kStage = 0x60A60, kArea = 0x60A61, kCameraX = 0x6099A, kCameraY = 0x6099E;
constexpr uint32_t kBoss = 0x62796;
constexpr uint32_t kTokiX = 0x60A9A, kTokiY = 0x60A9C; // on the screen

// (what a player does with this game: to the right more than to the left, and shooting)
struct Play {
    const char *keys;
    unsigned long least, most;
};
constexpr const char *kPlays[] = {"right", "right", "right+jump", "right+jump", "right+shoot", "right+up", "right+down", "right+up+shoot",
                                  "left", "left+jump", "left+shoot", "up", "up+shoot", "up+jump", "down", "down+shoot", "jump",
                                  "shoot", "shoot+jump", "right+down+shoot"};
constexpr const char *kAlive = "poke 60A5F 5\n"; // its lives, again and again

inline Play Next(const Board &, std::mt19937 &random) {
    return {kPlays[random() % std::size(kPlays)], 4, 39};
}

inline int Byte(const Board &board, uint32_t at) {
    return board.ram[at - kRamStart];
}
inline int Lost(const Board &board) { // what the boss lacks to 99, or -1 without one: its bar is at the top (F2AE draws it from here)
    const auto *row = &board.picture.text[4 * 32];
    if (std::none_of(row, row + 32, [](const Square &s) { return s.drawing == 0x80; })) {
        return -1;
    }
    const uint32_t boss = Byte(board, kBoss + 0x25) == 0x26 ? kBoss + 0x5C : kBoss;
    return std::max(0, 99 - static_cast<int>(board.Word(boss + 0x46)));
}

using Key = std::tuple<int, int, int, int, int, int, int>; // stage, area, how much the boss has lost, camera, Toki

inline Key Where(const Board &board) {
    const auto word = [&](uint32_t at) { return static_cast<int16_t>(board.Word(at)); };
    return {Byte(board, kStage), Byte(board, kArea), Lost(board), word(kCameraX) >> 5, word(kCameraY) >> 5, word(kTokiX) >> 6, word(kTokiY) >> 6};
}
inline long Near(const Key &key) { return std::get<2>(key); }
inline long Near(const Board &board) { return Lost(board); }

inline int Begin(const Board &board) { return Byte(board, kStage); }
// 1 when the stretch is over, -1 when the game is, 0 while it goes on
inline int Ended(int first, const Board &board) {
    const int now = Byte(board, kStage);
    return now == first ? 0 : now == first + 1 ? 1 : -1;
}

} // namespace toki::explore
