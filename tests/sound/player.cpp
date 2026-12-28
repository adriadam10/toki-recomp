// SPDX-License-Identifier: GPL-3.0-only
// Who sounds when there is no room for all (docs/sound.md), with sounds of our own: it needs nothing of the game.
// Usage: ctest --test-dir build -R player
#include "sound.h"

#include <cmath>
#include <cstdio>

namespace {

int g_wrong = 0;

// Each sound is one value all along, so that the mix says which are sounding
toki::Sound Flat(bool voice, unsigned priority, unsigned channels, int value, long length = 5000, long loop = -1) {
    return {loop, {loop < 0 ? length : -1}, {voice, priority, channels}, std::vector<int16_t>(static_cast<size_t>(length), static_cast<int16_t>(value))};
}

float After(toki::Player &player, size_t count) {
    std::vector<float> out(count);
    player.Mix(out.data(), count);
    return out.back() * toki::kLoudest;
}

void Check(const char *what, float got, float want) {
    const bool ok = std::abs(got - want) < 1;
    printf("%s %s: %.0f, should be %.0f\n", ok ? "ok " : "NO ", what, static_cast<double>(got), static_cast<double>(want));
    g_wrong += !ok;
}

} // namespace

int main() {
    const toki::Sounds sounds = {
        {0x10, Flat(false, 150, 7, 1000, 3000, 1000)}, {0x18, Flat(false, 150, 4, 3000, 3000, 0)},
        {0x32, Flat(false, 50, 1, 10)}, {0x33, Flat(false, 50, 1, 20)}, {0x34, Flat(true, 50, 1, 100)}, {0x35, Flat(true, 50, 1, 200)},
        {0x3B, Flat(false, 60, 2, 40)}, {0x46, Flat(false, 70, 4, 80)}, {0x67, Flat(true, 90, 1, 400)},
    };
    constexpr size_t kStarted = 600; // past the delay, and before any of them ends
    const auto play = [&](std::initializer_list<unsigned> numbers, size_t count) {
        toki::Player player(sounds);
        for (const unsigned number : numbers) {
            player.Order(number);
        }
        return After(player, count);
    };
    Check("music and two effects fit", play({0x10, 0x32, 0x33}, kStarted), 1030);
    Check("a third with more priority takes the places it needs", play({0x10, 0x32, 0x33, 0x3B}, kStarted), 1040);
    Check("a third with less is lost", play({0x10, 0x3B, 0x32}, kStarted), 1040);
    Check("an effect that is too big is lost, and silences nobody", play({0x10, 0x32, 0x46}, kStarted), 1010);
    Check("with a smaller song it fits", play({0x18, 0x46}, kStarted), 3080);
    Check("the same effect twice", play({0x32, 0x32}, kStarted), 20);
    Check("six places, though there are channels", play({0x32, 0x32, 0x32, 0x33, 0x33, 0x33, 0x33}, kStarted), 90);
    Check("four voices", play({0x34, 0x34, 0x35, 0x35}, kStarted), 600);
    Check("a fifth takes the first's line", play({0x34, 0x34, 0x35, 0x35, 0x67}, kStarted), 900);
    Check("a fifth with less priority is lost", play({0x67, 0x67, 0x67, 0x67, 0x34}, kStarted), 1600);
    Check("a voice does not take the music's channels", play({0x10, 0x32, 0x33, 0x34}, kStarted), 1130);
    Check("a song goes on after its last sample", play({0x10}, 20000), 1000);
    Check("an effect ends", play({0x32}, 20000), 0);
    Check("a number that is no sound", play({0x32, 0x90, 0x7F}, kStarted), 10);

    toki::Player player(sounds);
    player.Order(0x10);
    player.Order(0x34);
    After(player, kStarted);
    player.Order(0xFF);
    const float fifth = After(player, toki::kSoundRate / 5); // 100 dB a second: a tenth after a fifth of one
    Check("silence: the notes go out, the voices stop at once", fifth, 100);
    Check("and then nothing", After(player, toki::kSoundRate), 0);
    printf("%s\n", player.Silent() && !g_wrong ? "all well" : "WRONG");
    return g_wrong || !player.Silent();
}
