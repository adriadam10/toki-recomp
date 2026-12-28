// SPDX-License-Identifier: GPL-3.0-only
#include "soundboard.h"

namespace toki::sound {

namespace {

constexpr bool Bit(unsigned a, unsigned n) {
    return a >> n & 1;
}
uint8_t Cross(uint8_t v, unsigned x, unsigned y) { // two bits change places
    const unsigned differ = (v >> x ^ v >> y) & 1;
    return static_cast<uint8_t>(v ^ (differ << x | differ << y));
}

// The program's chip hides its data one way and its instructions another
uint8_t Data(unsigned a, uint8_t v) {
    v ^= Bit(a, 9) && Bit(a, 8) ? 0x80 : 0;
    v ^= Bit(a, 11) && Bit(a, 4) && Bit(a, 1) ? 0x40 : 0;
    v ^= Bit(a, 11) && !Bit(a, 8) && Bit(a, 1) ? 0x04 : 0;
    v ^= !Bit(a, 11) && Bit(a, 9) && Bit(a, 2) ? 0x01 : 0;
    return Bit(a, 8) && Bit(a, 4) ? Cross(v, 3, 2) : v;
}
uint8_t Opcode(unsigned a, uint8_t v) {
    v ^= Bit(a, 9) && Bit(a, 8) ? 0x80 : 0;
    v ^= Bit(a, 11) && Bit(a, 4) && Bit(a, 1) ? 0x40 : 0;
    v ^= Bit(a, 12) ? 0x20 : 0;
    v ^= !Bit(a, 6) && Bit(a, 1) ? 0x10 : 0;
    v ^= !Bit(a, 12) && Bit(a, 2) ? 0x08 : 0;
    v ^= Bit(a, 11) && !Bit(a, 8) && Bit(a, 1) ? 0x04 : 0;
    v ^= !Bit(a, 11) && Bit(a, 9) && Bit(a, 2) ? 0x01 : 0;
    v = Bit(a, 8) && Bit(a, 4) ? Cross(v, 3, 2) : v;
    v = Bit(a, 12) && Bit(a, 9) ? Cross(v, 5, 4) : v;
    return Bit(a, 11) && !Bit(a, 6) ? Cross(v, 7, 6) : v;
}

std::vector<uint8_t> Voices(const std::vector<uint8_t> &rom) {
    std::vector<uint8_t> out(rom.size());
    for (size_t a = 0; a < out.size(); a++) { // address lines 13 and 15 are crossed
        out[a] = rom[(a & ~size_t{0xA000}) | (a >> 2 & 0x2000) | (a << 2 & 0x8000)];
    }
    return out;
}

} // namespace

Roms ReadRoms(const std::filesystem::path &folder) {
    using arcade::sound::Read;
    return {Read(folder / "8.m3", 0x2000), Read(folder / "7.m7", 0x10000), Read(folder / "9.m1", 0x20000)};
}

Soundboard::Soundboard(const Roms &roms)
    : Board(1), m_data(0x2000), m_opcodes(0x2000), m_songs(roms.songs), m_voices(Voices(roms.voices)), m_oki(m_voices.data(), m_voices.size()) {
    for (unsigned a = 0; a < 0x2000; a++) {
        m_data[a] = Data(a, roms.program[a]);
        m_opcodes[a] = Opcode(a, roms.program[a]);
    }
    m_cpu.Reset();
}

void Soundboard::Command(uint8_t number) {
    m_latch[0] = number;
    m_latch[1] = static_cast<uint8_t>(number == 0 ? 0 : number == 0xFF ? 0x82 : 0x80 | number >> 7);
    m_pending = true;
    m_irq18 = true;
    Line();
}

void Soundboard::Line() {
    m_cpu.SetInterruptLine((m_irq10 && !m_in10) || (m_irq18 && !m_in18));
}

uint16_t Soundboard::Vector() {
    uint16_t to = 0x38;
    if (m_irq18 && !m_in18) {
        m_in18 = true;
        m_irq18 = false;
        to = 0x18;
    } else if (m_irq10 && !m_in10) {
        m_in10 = true;
        to = 0x10;
    }
    Line();
    return to;
}

void Soundboard::ymfm_update_irq(bool up) {
    m_irq10 = up;
    Line();
}

uint8_t Soundboard::ReadOpcode(uint16_t a) {
    return a < 0x2000 ? m_opcodes[a] : Read(a);
}

uint8_t Soundboard::Read(uint16_t a) {
    if (a < 0x2000) {
        return m_data[a];
    }
    if (a < 0x2800) {
        return m_ram[a - 0x2000];
    }
    if (a >= 0x8000) {
        return m_songs[(m_bank * 0x8000u + (a - 0x8000u)) % m_songs.size()];
    }
    switch (a) {
    case 0x4008: return m_fm.read_status();
    case 0x4010: return m_latch[0];
    case 0x4011: return m_latch[1];
    case 0x4012: return m_pending ? 0 : 1;
    case 0x4013: return 0; // no coin
    case 0x6000: return m_oki.Read();
    default: return 0xFF;
    }
}

void Soundboard::Write(uint16_t a, uint8_t value) {
    if (a >= 0x2000 && a < 0x2800) {
        m_ram[a - 0x2000] = value;
        return;
    }
    switch (a) {
    case 0x4000: m_pending = false; break;
    case 0x4001:
    case 0x4003:
        m_in18 = false;
        Line();
        break;
    case 0x4002:
        m_in10 = false;
        Line();
        break;
    case 0x4007: m_bank = value & 1; break;
    case 0x4008: m_fm.write_address(value); break;
    case 0x4009: m_fm.write_data(value); break;
    case 0x6000: m_oki.Write(value); break;
    default: break;
    }
}

Soundboard::Sample Soundboard::Next() {
    Sample out{};
    for (const int channel : NextFm()) {
        out.fm += channel;
    }
    m_voicePhase += kVoiceClock * kFmDivider;
    while (m_voicePhase >= kClock * 132) {
        m_voicePhase -= kClock * 132;
        m_voice = m_oki.Step();
    }
    out.voice = m_voice;
    return out;
}

} // namespace toki::sound
