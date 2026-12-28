// SPDX-License-Identifier: GPL-3.0-only
// The sound board of Toki, for the set-up and the tests: a ciphered Z80 and a YM3812 at 3.58 MHz, and a voice chip. Facts about it from
// MAME's seibusound.cpp, sei80bu.cpp and toki.cpp.
#pragma once

#include "board.h"
#include "make.h"
#include "okim6295.h"
#include "ym3812.h"

#include <array>
#include <vector>

namespace toki::sound {

constexpr uint32_t kClock = 3579545;      // the processor's and the FM chip's
constexpr uint32_t kFmDivider = 72;       // clocks a sample
constexpr unsigned kRate = kClock / kFmDivider;
constexpr uint32_t kVoiceClock = 1000000; // a sample every 132 of them: 7,576 a second

struct Roms {
    std::vector<uint8_t> program; // 8.m3, ciphered
    std::vector<uint8_t> songs;   // 7.m7, in two banks
    std::vector<uint8_t> voices;  // 9.m1, with its address lines crossed
};
Roms ReadRoms(const std::filesystem::path &folder); // throws std::runtime_error

class Soundboard : public arcade::sound::Board<arcade::sound::Ym3812> {
public:
    explicit Soundboard(const Roms &roms);

    // The game's order, as its interrupt gives it once a picture (1D86A)
    void Command(uint8_t number) override;
    // On to the next FM sample: music and effects, and the voices
    struct Sample {
        int fm, voice;
    };
    Sample Next();
    const std::array<uint8_t, 0x800> &Ram() const { return m_ram; }
    // Its program has done all it had to and waits for the next tick
    bool Waiting() const { return m_cpu.pc >= 0x126 && m_cpu.pc <= 0x12A; }

    uint8_t Read(uint16_t address) override;
    uint8_t ReadOpcode(uint16_t address) override;
    void Write(uint16_t address, uint8_t value) override;
    uint16_t Vector() override;
    void ymfm_update_irq(bool up) override;

private:
    void Line();

    std::vector<uint8_t> m_data, m_opcodes, m_songs, m_voices;
    std::array<uint8_t, 0x800> m_ram{};
    unsigned m_bank = 0;
    uint8_t m_latch[2] = {};
    bool m_pending = false;
    // The two interrupts: 10, the FM chip's timer; 18, an order from the game
    bool m_irq10 = false, m_irq18 = false, m_in10 = false, m_in18 = false;
    uint32_t m_voicePhase = 0;
    int32_t m_voice = 0;
    cps2recomp::Okim6295 m_oki;
};

} // namespace toki::sound
