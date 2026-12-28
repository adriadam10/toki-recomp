// SPDX-License-Identifier: GPL-3.0-only
// The game running: its controls, what it asks of the sound and the picture it draws, on arcade/board's machine.
#pragma once

#include "machine.h"
#include "picture.h"

#include <vector>

namespace toki {

struct Controls {
    uint16_t switches = 0xFFDF; // the board's two DIP switches: every option at its default
    uint16_t players = 0xFFFF;  // 0 is pressed
    uint16_t starts = 0xFFFF;
    uint8_t coins = 0; // slots a coin has just gone into: 1, 2
};

#ifdef TOKI_CHIPS
void ChipsWrite(Cpu &c, unsigned number, uint16_t value); // tests/picture/chips.cpp
std::vector<uint16_t> ChipsRegisters();
bool ChipsMoved(); // whether a register changed while the picture was being shown
std::vector<uint8_t> ChipsMemory(); // as the picture was made: with the list of sprites it was shown with
#endif

class Board : public Machine {
public:
    using Machine::Machine;
    // The game up to its next picture
    void RunFrame(const Controls &controls);
    // The line that is being shown in `later` cycles from now, as the game counts them; 0 before the picture starts
    int Line(const Cpu &c, unsigned later) const {
        const int line = Machine::Line(c, later);
        return line ? line + kFirstLine : 0;
    }
    // Where the game's cameras are, for a wide picture
    toki::Level Level() const;
    static Board &Current() { return static_cast<Board &>(Machine::Current()); }

    Controls controls;
    std::vector<uint16_t> commands; // what the game asked of the sound since the last picture
    Picture picture;

private:
    void Began() override { picture.Begin(); }
    void Ended() override { picture.End(); }
};

} // namespace toki
