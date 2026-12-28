// SPDX-License-Identifier: GPL-3.0-only
#include "board.h"

namespace toki {

void Board::RunFrame(const Controls &now) {
    controls = now;
    commands.clear();
    Run();
}

Level Board::Level() const {
    const auto word = [&](uint32_t at) { return static_cast<uint16_t>(Word(at)); };
    return {Program().data(), word(0x6099A), word(0x6099E), word(0x609A2), word(0x609A6)};
}

// (now and then the game reads where there is nothing: hanging from a vine, Toki may be given the figure -2, and is not seen for a while)
uint32_t IoRead(Cpu &c, uint32_t address, unsigned bytes) {
    const Controls &now = Board::Current().controls;
    uint32_t word = 0;
    switch (address & ~1u) {
    case 0xC0000: word = now.switches; break;
    case 0xC0002: word = now.players; break;
    case 0xC0004: word = now.starts; break;
    // The coin slots: which, and A0 for a coin not counted yet (the refresh interrupt reads them once a picture)
    case 0x80004: word = now.coins; break;
    case 0x80006: word = now.coins ? 0xA0 : 0; break;
    case 0x8000A: break; // the sound is always ready for the next command
    default: Nowhere(c, "read of", address);
    }
    return bytes == 2 ? word : (address & 1) ? word & 0xFF : word >> 8;
}

void IoWrite(Cpu &c, uint32_t address, [[maybe_unused]] unsigned bytes, uint32_t value) {
#ifdef TOKI_CHIPS
    if (address >= 0xA0000 && address < 0xA0060 && bytes == 2) {
        ChipsWrite(c, (address - 0xA0000) / 2, static_cast<uint16_t>(value));
        return;
    }
#endif
    if (address == 0x80000) {
        Board::Current().commands.push_back(static_cast<uint16_t>(value));
    } else if ((address & ~0xFu) != 0x80000) { // (the rest of the sound's handshake)
        Nowhere(c, "write to", address);
    }
}

} // namespace toki
