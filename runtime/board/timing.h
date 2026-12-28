// SPDX-License-Identifier: GPL-3.0-only
// The board's times, for arcade/board: the processor at 10 MHz, pictures of 390 x 258 dots at 6 MHz, 59.63 a second, and an interrupt
// as each one ends.
#pragma once

#include <cstdint>

namespace toki {

constexpr int kWidth = 256, kHeight = 224;
constexpr uint64_t kClock = 10'000'000;                    // cycles a second
constexpr unsigned kLines = 258;                           // of a picture, with the ones that are not shown
constexpr uint64_t kPictureCycles = 167'700, kPictures = 1; // so many cycles for so many pictures

struct Asks {
    unsigned level, after; // an interrupt, and how many lines after the picture's last one
};
constexpr Asks kInterrupts[] = {{1, 0}};
constexpr bool kUntilAttended = false; // going into it is enough for it to stop asking

} // namespace toki
