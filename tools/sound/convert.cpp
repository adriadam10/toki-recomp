// SPDX-License-Identifier: GPL-3.0-only
// Make the audio files the game plays, from the player's copy (arcade/setup/prepare.py runs this).
// Usage: make-sounds CHIPS OUT    CHIPS: the folder with 8.m3, 7.m7 and 9.m1. In OUT, a WAV for each number and sounds.txt
//                                 (arcade/sound/make.h says what its columns are, and runtime/sound/sound.h the last three)
#include "soundboard.h"

#include <cstdio>
#include <stdexcept>

namespace {

using namespace toki::sound;

class One : public arcade::sound::Alone {
public:
    One(const Roms &roms, unsigned number, bool voice) : m_board(roms), m_place(voice ? 0x44 : 0x1F), m_voice(voice) {
        for (unsigned i = 0; i < kRate; i++) {
            m_board.Next();
        }
        m_board.Command(static_cast<uint8_t>(number));
        for (unsigned waited = 0; m_board.Ram()[m_place] != number; waited++) {
            if (waited > kRate) {
                throw std::runtime_error("it did not start");
            }
            m_board.Next();
        }
        m_board.Command(0);
    }
    int Next() override {
        const auto sample = m_board.Next();
        return sample.fm + sample.voice;
    }
    bool Waiting() const override { return m_board.Waiting(); }
    uint32_t Held() const override { return m_board.Ram()[m_place] ? 1 : 0; }
    std::string State() const override { // (a voice has no score: it ends)
        return m_voice ? "" : std::string(m_board.Ram().begin() + 0x5C, m_board.Ram().begin() + 0x323);
    }

private:
    Soundboard m_board;
    size_t m_place; // six bytes for each sound being played: the first is its number, or 0
    bool m_voice;
};

} // namespace

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: make-sounds CHIPS OUT\n");
        return 2;
    }
    try {
        const Roms roms = ReadRoms(argv[1]);
        // The board's table: twenty bytes for each number (its program, 1160), with its kind, its priority and its channels. Past the last
        // sound there are the songs' own bytes. (The songs are the first and the longest)
        std::vector<arcade::sound::Numbered> table;
        const size_t start = (roms.songs.at(8) | roms.songs.at(9) << 8) - 0x8000;
        for (unsigned number = 1; number <= 0x6A; number++) {
            const uint8_t *entry = &roms.songs.at(start + number * 20);
            const unsigned kind = entry[0] & 7, channels = entry[2];
            if (entry[0] != 0xFF && (kind == 1 || kind == 2 || kind == 7) && channels >= 1 && channels <= arcade::sound::kFmChannels) {
                table.push_back({number, 1, std::to_string(kind == 7) + " " + std::to_string(entry[1]) + " " + std::to_string(channels)});
            }
        }
        arcade::sound::Make(argv[2], kRate, table, [&](unsigned number) {
            return std::make_unique<One>(roms, number, (roms.songs[start + number * 20] & 7) == 7);
        });
    } catch (const std::exception &error) {
        fprintf(stderr, "make-sounds: %s\n", error.what());
        return 1;
    }
}
