#pragma once

// -----------------------------------------------------------------------------
//  Sound on CHGame's buzzer.
//
//  The original streamed three music tracks from the SD card
//  (original/music/LeWord02.raw - 04.raw: the cassettes of its music menu)
//  and played five sampled effects (original/src/sounds/*.h). CHGame plays
//  one note at a time, so the tracks are three melodies written for it, and
//  each effect is a step table shaped like the sample it replaces: the dings
//  climb from about B to D sharp, as the samples do.
// -----------------------------------------------------------------------------

#include <CHGame.h>
#include "../utils/Enums.h"

namespace Music {

    // Success: the word guessed. A quick fanfare.
    AUDIO_STEPS(SUCCESS) = {
        AUDIO_STEP(2093, 0, 70), AUDIO_REST(24), AUDIO_STEP(2093, 0, 70), AUDIO_REST(24),
        AUDIO_STEP(2637, 0, 90), AUDIO_STEP(3136, 0, 90), AUDIO_STEP(4186, 0, 260),
    };

    // Ding_00 - Ding_03: one to four letters of a guess are in the word.
    AUDIO_STEPS(DING_00) = { AUDIO_STEP(1976, 0, 70), AUDIO_STEP(1976, 1900, 160) };
    AUDIO_STEPS(DING_01) = { AUDIO_STEP(2093, 0, 70), AUDIO_STEP(2093, 2010, 160) };
    AUDIO_STEPS(DING_02) = { AUDIO_STEP(2349, 0, 70), AUDIO_STEP(2349, 2260, 160) };
    AUDIO_STEPS(DING_03) = { AUDIO_STEP(2489, 0, 70), AUDIO_STEP(2489, 2390, 160) };

    // In the order of Sounds::Effects.
    static const audio::Effect EFFECTS[] = {
        AUDIO_EFFECT(SUCCESS, 3),
        AUDIO_EFFECT(DING_00, 1),
        AUDIO_EFFECT(DING_01, 1),
        AUDIO_EFFECT(DING_02, 1),
        AUDIO_EFFECT(DING_03, 1),
    };

    // The three tracks, (MIDI note, length) pairs, 0 = a rest. Track 1 is the
    // green cassette, 2 the red, 3 the blue.

    // Track 1: C major, bright and bouncing.
    static const uint8_t TRACK_1[] = {
        84,2, 88,2, 91,2, 88,2, 89,2, 93,2, 91,4,
        88,2, 91,2, 96,2, 91,2, 93,2, 91,2, 89,2, 88,2,
        86,2, 89,2, 93,2, 89,2, 88,2, 91,2, 89,2, 86,2,
        84,2, 88,2, 86,2, 83,2, 84,6, 0,2,
    };

    // Track 2: A minor, slower.
    static const uint8_t TRACK_2[] = {
        93,3, 96,1, 100,2, 98,2, 96,2, 95,2, 93,4,
        91,3, 93,1, 95,2, 96,2, 95,2, 91,2, 88,4,
        89,2, 93,2, 96,2, 93,2, 95,2, 91,2, 88,2, 91,2,
        93,2, 92,2, 93,2, 95,2, 93,6, 0,2,
    };

    // Track 3: G major, a march.
    static const uint8_t TRACK_3[] = {
        91,1, 91,1, 95,2, 98,2, 95,2, 91,2, 93,2, 95,4,
        96,2, 95,2, 93,2, 91,2, 90,2, 91,2, 93,4,
        91,1, 91,1, 95,2, 98,2, 103,2, 102,2, 100,2, 98,2,
        96,2, 95,2, 93,2, 90,2, 91,6, 0,2,
    };

    static const audio::Melody TRACKS[3] = {
        { TRACK_1, sizeof(TRACK_1) / 2, 115, 16 },
        { TRACK_2, sizeof(TRACK_2) / 2, 140, 18 },
        { TRACK_3, sizeof(TRACK_3) / 2, 110, 14 },
    };

}


// The original's Sounds, on the buzzer. The sound setting (both, music,
// effects, none) is passed in, as it was.
struct Sounds {

    enum class Effects : uint8_t {
        Success,
        Ding_00,
        Ding_01,
        Ding_02,
        Ding_03,
    };

    void begin() {

        audio::begin(Music::EFFECTS, sizeof(Music::EFFECTS) / sizeof(Music::EFFECTS[0]), true);

    }

    void playTheme(uint8_t themeToPlay, SoundSettings soundSettings) {

        switch (soundSettings) {

            case SoundSettings::Music:
            case SoundSettings::Both:
                audio::melody(Music::TRACKS[themeToPlay % 3], true);
                break;

            default:
                audio::stopMusic();
                break;

        }

    }

    // The original faded its music out as a game began; the buzzer just stops.
    void muteTheme() {

        audio::stopMusic();

    }

    void playSoundEffect(Effects soundEffect, SoundSettings soundSettings) {

        switch (soundSettings) {

            case SoundSettings::SFX:
            case SoundSettings::Both:
                audio::sfx(soundEffect);
                break;

            default: break;

        }

    }

};
