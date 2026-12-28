// SPDX-License-Identifier: GPL-3.0-only
// Who sounds when there is no room for all, as the board had it: its game was heard with those rules (docs/sound.md). What each sound is
// is in sounds.txt: 1 for a recorded voice or 0 for music and effects, its priority, and how many of the nine channels it takes.
#pragma once

#include "mixer.h"

namespace toki {

using arcade::LoadSounds;
using arcade::Sound;
using arcade::Sounds;
constexpr int kSoundRate = 49715; // samples a second, of every file
// What is a 1 in the mix. Two whole games did not go over 37,000, a voice at its loudest with the music under it
constexpr float kLoudest = 40000;

class Player : public arcade::Mixer {
public:
    explicit Player(const Sounds &sounds) : Mixer(sounds, kSoundRate, kLoudest) {}
    // What the game asks for: a sound's number, FF for silence; any other is nothing, as in the board
    void Order(unsigned number) override;

private:
    static constexpr unsigned kChannels = 9, kPlaces = 6, kVoices = 4;
    // A voice's `place` is two things: which of m_voices it has, and, from this on, which of the chip's four lines
    static constexpr int kLine = 8;

    void Freed(Playing &sound, size_t part) override;
    void Start(const Sound &sound, const Sound *(&place), int index);
    void PutOut(const Sound *(&place));
    unsigned Lines() const; // the voices sounding, a bit each

    const Sound *m_places[kPlaces] = {}, *m_voices[kVoices] = {};
    unsigned m_free = kChannels;
};

} // namespace toki
