// SPDX-License-Identifier: GPL-3.0-only
// What arcade/cpu/m68000 has to know of this game: its name, its memory and its drawing orders (picture/orders.cpp). It is part of what
// translated code depends on, so it hardly changes.
#pragma once

#include <stdint.h>

#define ARCADE_GAME toki
#define ARCADE_DRAWS(X) X(Text) X(Back) X(Front) X(Colour) X(Piece) X(Order)
#define ARCADE_READS(X) X(Text) X(Colour) X(Piece)

namespace toki {
constexpr uint32_t kRomSize = 0x60000, kRamStart = 0x60000;
#ifdef TOKI_CHIPS
constexpr uint32_t kRamSize = 0x10000; // for the tests that compare: with the chips' memory
#else
constexpr uint32_t kRamSize = 0xD800;
#endif
} // namespace toki
