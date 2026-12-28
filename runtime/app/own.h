// SPDX-License-Identifier: GPL-3.0-only
// What arcade/app has to know of this game: its names, its switches, its words, where its records are, and how its board is given the
// controls and its picture is shown.
#pragma once

#include <SDL3/SDL.h>

#include <cstdint>

#include "board.h"
#include "controls.h"
#include "menu/words.h"

namespace own {

inline constexpr const char *kId = "toki-recomp";  // the package's name, the program's, the data folder's
inline constexpr const char *kTitle = "Toki";
inline constexpr const char *kRepo = "adriadam10/toki-recomp";  // on GitHub: where an update comes from
inline constexpr const char *kCopy = "toki.zip";                // the player's copy, in the data folder's game/
inline constexpr const char *kFirst = "SHOOT", *kSecond = "JUMP";  // its two buttons, for the orders of live.h

// The board's switches: the usual ones, with a stick for each player, and the settings that change some, as recomplauncher.json names them
struct Switch {
    const char *name;
    unsigned mask;
};
inline constexpr unsigned kUsual = 0xFFDF;
inline constexpr Switch kSwitches[] = {{"lives", 0x0300}, {"bonus_life", 0x0C00}, {"difficulty", 0x3000}, {"continue", 0x4000}, {"demo_sounds", 0x8000}};

// The records: twenty scores of four bytes, twenty names of four and the twenty areas they got to; and the score to beat, shown while
// playing, which is the first of them. They are there when the first and last bytes are these
struct Record {
    uint32_t at, size;
    uint8_t first, last;
};
inline constexpr Record kRecords[] = {{0x66B5E, 0xB4, 0x00, 0x03}, {0x60008, 4, 0x00, 0x00}};

inline void Restored(toki::Board &) {}  // (they have just been put back: the game writes them on the picture later)

inline constexpr rmenu::Phrase kWords[] = {
    {"Your copy of Toki (toki.zip)", "Tu copia de Toki (toki.zip)", "Votre copie de Toki (toki.zip)", "Deine Kopie von Toki (toki.zip)",
     "La tua copia di Toki (toki.zip)"},
};

// How large what Show gives can be, and how many of the game's dots it is across: more in a wide picture
inline constexpr int kMostWidth = (toki::kWidth + 2 * toki::kSide) * toki::kFine, kMostHeight = toki::kHeight * toki::kFine;
int Columns();
// The picture to `out`, 0xAARRGGBB, and its size; `between`, the one that is `part` of the way from the last one to this one
SDL_Point Show(const toki::Board &board, const toki::Drawings &drawings, bool between, float part, uint32_t *out);
// What the board is told for a picture, of what each player holds and held the one before. A coin counts once, as it goes in
toki::Controls Say(const uint32_t (&held)[controls::kPlayers], const uint32_t (&before)[controls::kPlayers], uint16_t switches);

}  // namespace own
