// SPDX-License-Identifier: GPL-3.0-only
// What arcade/tests/run has to know of this game: the names of its keys, what there is in a dump and the orders of its own:
//   wide FILE         what the player sees with the level's sides
//   between FILE PART the wide one, on the way from the picture before: 0 is that one and 1 this
// In `live-chips` a dump also has the chips' memory and registers, for tests/picture/reference.py. Every option is at its default: no dip
#pragma once

#include "board.h"
#include "ppm.h"

#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace toki::play {

constexpr size_t kShared = 0xD800; // of the memory, what the game itself uses: both builds have it

inline bool Press(Controls &controls, const std::string &key) {
    struct Key {
        uint16_t Controls::*word;
        uint16_t bit;
    };
    static const std::map<std::string, Key> kKeys = {
        {"up", {&Controls::players, 0x01}},     {"down", {&Controls::players, 0x02}},  {"left", {&Controls::players, 0x04}},
        {"right", {&Controls::players, 0x08}},  {"shoot", {&Controls::players, 0x10}}, {"jump", {&Controls::players, 0x20}},
        {"service", {&Controls::starts, 0x04}}, {"start", {&Controls::starts, 0x08}},  {"start2", {&Controls::starts, 0x10}},
    };
    if (key == "coin") {
        controls.coins = 1;
        return true;
    }
    const auto found = kKeys.find(key);
    if (found == kKeys.end()) {
        return false;
    }
    controls.*found->second.word &= static_cast<uint16_t>(~found->second.bit);
    return true;
}

inline bool Dip(Controls &, const std::string &, unsigned long) {
    return false;
}

inline void Dump(const Board &board, const std::string &path) {
    std::ofstream file(path, std::ios::binary);
#ifndef TOKI_CHIPS
    file.write(reinterpret_cast<const char *>(board.ram.data()), kRamSize);
#else
    static_cast<void>(board);
    const std::vector<uint8_t> memory = ChipsMemory();
    file.write(reinterpret_cast<const char *>(memory.data()), static_cast<std::streamsize>(memory.size()));
    for (const uint16_t word : ChipsRegisters()) {
        file.put(static_cast<char>(word >> 8)).put(static_cast<char>(word));
    }
    file.put(0).put(ChipsMoved());
#endif
}

#ifdef TOKI_CHIPS
inline bool More(Board &, const Drawings &, const std::string &, std::istringstream &) {
    return false;
}
#else
inline bool More(Board &board, const Drawings &drawings, const std::string &order, std::istringstream &in) {
    constexpr int kWide = kWidth + 2 * kSide;
    const toki::Level level = board.Level();
    std::string path;
    float part = 1;
    if (order == "wide" && in >> path) {
        std::vector<uint32_t> seen(static_cast<size_t>(kWide * kHeight));
        board.picture.ComposeWide(drawings, level, seen.data());
        Write(path, seen, kWide);
    } else if (order == "between" && in >> path >> part) {
        std::vector<uint32_t> seen(static_cast<size_t>(kWide * kHeight * kFine * kFine));
        board.picture.ComposeBetween(drawings, &level, part, seen.data());
        Write(path, seen, kWide * kFine);
    } else {
        return false;
    }
    return true;
}
#endif

} // namespace toki::play
