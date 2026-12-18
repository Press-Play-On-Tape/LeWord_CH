#pragma once

#include "../platform/CHGamePlatform.h"
#include "Constants.h"
#include "Enums.h"

// A big letter drifting across behind the screens.
struct Letter {

    int16_t x;
    int8_t y;
    int8_t speed;
    uint8_t image;

    Direction direction = Direction::Left;

    void init() {

        this->y = rnd(-32, 128);
        this->x = rnd(-512, 512);
        this->speed = rnd(0, 3);
        this->image = rnd(0, 36);
        this->direction = this->x <= 0 ? Direction::Right : Direction::Left;

    }

    // Off one side: back in, a new letter, somewhere off the other.
    void respawn() {

        this->y = rnd(-32, 128);
        this->x = this->direction == Direction::Left ? rnd(128, 512) : rnd(-512, 0);
        this->speed = rnd(0, 3);
        this->image = rnd(0, 36);

    }

};

struct TitleScreenVars {

    uint8_t delay = 0;
    uint8_t charIndex = 0;
    uint8_t frameIndex = 0;
    uint8_t noWords = 0;                    // frames left of "no word list on the SD card"

    TitleScreenMode index = TitleScreenMode::English;

};

struct StatisticsScreenVars {

    StatisticsMode mode = StatisticsMode::PageOne;
    uint8_t numberOfAttempts = 0;

    void reset() {

        this->mode = StatisticsMode::PageOne;

    }

};

struct KeyboardVars {

    uint8_t xCursor = 0;
    uint8_t yCursor = 0;

    KeyState keys[26];

    void reset() {

        for (uint8_t i = 0; i < 26; i++) {
            keys[i] = KeyState::Visible;
        }

    }

};

struct GuessesVar {

    char chars[6][5];
    GuessState state[6][5];
    uint8_t xCursor = 0;
    uint8_t yCursor = 0;

    void reset() {

        for (uint8_t y = 0; y < 6; y++) {

            for (uint8_t x = 0; x < 5; x++) {
                this->chars[y][x] = ' ';
                this->state[y][x] = GuessState::Dashed;
            }

        }

        this->xCursor = 0;
        this->yCursor = 0;

    }

};

struct GamePlayVars {

    GameMode mode = GameMode::English;
    KeyboardVars keyboard;
    GuessesVar guesses;
    uint8_t cursor;

    uint8_t showInvalidWord_Count = 0;
    CheckState checkState = CheckState::Normal;
    uint8_t cancelButton = 0;

    char selectedWord[5] = { ' ', ' ', ' ', ' ', ' ' };

};

struct SplashScreenVars {

    uint8_t buttonCounter = 0;

};
