// SPDX-License-Identifier: GPL-3.0-only
#include "sound.h"

#include <algorithm>
#include <iterator>

namespace toki {

namespace {

// The board took an order at its next tick; this is the middle of what it took, so that a sound comes when it did
constexpr long kDelay = kSoundRate * 53 / 10000;
// How many decibels a second are lost by notes that are let go, as measured in the board's songs; and when another sound takes their
// channels, a hundredth of a second for all
constexpr float kLetGo = 100, kTaken = 6000;

bool Voice(const Sound &sound) { return sound.about[0]; }
unsigned Priority(const Sound &sound) { return sound.about[1]; }
unsigned Channels(const Sound &sound) { return sound.about[2]; }

} // namespace

unsigned Player::Lines() const {
    unsigned lines = 0;
    for (const Playing &p : m_playing) {
        lines |= Voice(*p.sound) && !p.left ? 1u << (p.place / kLine) : 0;
    }
    return lines;
}

void Player::Freed(Playing &sound, size_t) {
    if (Voice(*sound.sound)) {
        m_voices[sound.place % kLine] = nullptr;
    } else {
        m_places[sound.place] = nullptr;
        m_free += Channels(*sound.sound);
    }
    sound.left = true;
}

// The board looks for what to silence by its number: every music or effect with it, but of the voices only the first
void Player::PutOut(const Sound *(&place)) {
    const Sound *sound = place;
    place = nullptr;
    if (!Voice(*sound)) {
        m_free += Channels(*sound);
        for (Playing &p : m_playing) {
            if (p.sound == sound && !p.left) {
                p.left = true;
                Fade(p, kLetGo);
            }
        }
        return;
    }
    auto first = m_playing.end();
    for (auto p = m_playing.begin(); p != m_playing.end(); ++p) {
        if (p->sound == sound && !p->left && (first == m_playing.end() || p->place / kLine < first->place / kLine)) {
            first = p;
        }
    }
    if (first != m_playing.end()) {
        m_playing.erase(first);
    }
}

void Player::Start(const Sound &sound, const Sound *(&place), int index) {
    place = &sound;
    if (Voice(sound)) {
        const unsigned lines = Lines();
        int line = 0;
        while (lines >> line & 1) {
            line++;
        }
        if (line < static_cast<int>(kVoices)) {
            m_playing.push_back({&sound, -kDelay, 1, line * kLine + index});
        }
        return;
    }
    unsigned channels = 0;
    for (const Playing &p : m_playing) {
        channels += Channels(*p.sound);
    }
    for (Playing &p : m_playing) {
        if (p.left && !Voice(*p.sound) && channels + Channels(sound) > kChannels) {
            channels -= Channels(*p.sound);
            Fade(p, kTaken);
        }
    }
    m_playing.push_back({&sound, -kDelay, 0, index});
}

void Player::Order(unsigned number) {
    if (number == 0xFF) {
        for (const Sound *&place : m_places) {
            if (place) {
                PutOut(place);
            }
        }
        for (const Sound *&place : m_voices) {
            if (place) {
                PutOut(place);
            }
        }
        return;
    }
    const auto found = m_sounds.find(number);
    if (found == m_sounds.end()) {
        return;
    }
    const Sound &sound = found->second;
    const auto gives = [&](const Sound *place) { return place && Priority(*place) <= Priority(sound); };
    if (Voice(sound)) {
        if (Lines() == (1u << kVoices) - 1) {
            const auto one = std::find_if(std::begin(m_voices), std::end(m_voices), gives);
            if (one == std::end(m_voices)) {
                return;
            }
            PutOut(*one);
        }
    } else if (m_free < Channels(sound)) {
        unsigned could = m_free;
        for (const Sound *place : m_places) {
            could += gives(place) ? Channels(*place) : 0;
        }
        if (could < Channels(sound)) {
            return;
        }
        for (const Sound *&place : m_places) {
            if (m_free < Channels(sound) && gives(place)) {
                PutOut(place);
            }
        }
    }
    const auto start = [&](auto &places) {
        const auto empty = std::find(std::begin(places), std::end(places), nullptr);
        if (empty != std::end(places)) {
            m_free -= Voice(sound) ? 0 : Channels(sound);
            Start(sound, *empty, static_cast<int>(empty - std::begin(places)));
        }
    };
    if (Voice(sound)) {
        start(m_voices);
    } else {
        start(m_places);
    }
}

} // namespace toki
