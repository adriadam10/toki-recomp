// SPDX-License-Identifier: GPL-3.0-only
// A game heard by the board and by the program (arcade/tests/sound/compare.h says how), its music and effects apart from its voices.
// Usage: sound-compare CHIPS SOUNDS OUT < ORDERS    CHIPS: the folder with 8.m3, 7.m7 and 9.m1; SOUNDS: what make-sounds made
#include "compare.h"
#include "sound.h"
#include "soundboard.h"
#include "timing.h"

#include <memory>

namespace {

// How many samples a picture takes
constexpr double kPicture = static_cast<double>(toki::kPictureCycles) / toki::kPictures / static_cast<double>(toki::kClock) * toki::sound::kClock / toki::sound::kFmDivider;

// The board as the game has it: each picture it is given an order, or a 0, which its processor also attends to
struct Fed {
    explicit Fed(const toki::sound::Roms &roms) : board(roms) {}
    toki::sound::Soundboard board;
    double due = 0;
    unsigned long samples = 0;
    bool given = false;

    void Order(unsigned number) {
        board.Command(static_cast<uint8_t>(number));
        given = true;
    }
    toki::sound::Soundboard::Sample Next() {
        if (static_cast<double>(samples++) >= due) {
            due += kPicture;
            if (!given) {
                board.Command(0);
            }
            given = false;
        }
        return board.Next();
    }
};

} // namespace

int main(int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, "usage: sound-compare CHIPS SOUNDS OUT < ORDERS\n");
        return 2;
    }
    const auto roms = toki::sound::ReadRoms(argv[1]);
    const auto sounds = toki::LoadSounds(argv[2]);
    std::vector<arcade::sound::Heard> all;
    for (const bool voices : {false, true}) {
        const std::string kind = voices ? "-voice" : "-fm";
        for (const auto &[name, before] : {std::pair{"board", toki::kSoundRate}, std::pair{"again", toki::kSoundRate + 333}}) {
            auto played = std::make_shared<Fed>(roms);
            for (int i = 0; i < before; i++) {
                played->board.Next();
            }
            all.push_back({name + kind, [played](unsigned n) { played->Order(n); },
                           [played, voices] { return voices ? played->Next().voice : played->Next().fm; }});
        }
        auto player = std::make_shared<toki::Player>(sounds); // (the two share nothing, so each can be heard by itself)
        all.push_back({"native" + kind,
                       [player, &sounds, voices](unsigned n) {
                           const auto found = sounds.find(n);
                           if (n == 0xFF || (found != sounds.end() && voices == (found->second.about[0] != 0))) {
                               player->Order(n);
                           }
                       },
                       [player] {
                           float one;
                           player->Mix(&one, 1);
                           return static_cast<int>(one * toki::kLoudest);
                       }});
    }
    return arcade::sound::Compare(argv[3], toki::kSoundRate, kPicture, all);
}
