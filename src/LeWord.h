#pragma once

#include "platform/CHGamePlatform.h"
#include "images/Images.h"
#include "utils/Constants.h"
#include "utils/Enums.h"
#include "utils/GameCookie.h"
#include "utils/Palettes.h"
#include "utils/Structs.h"
#include "sounds/Sounds.h"
#include "words/WordList.h"

class Game {

    private:
        TitleScreenVars titleScreenVars;
        SplashScreenVars splashScreenVars;
        StatisticsScreenVars statisticsScreenVars;

        GamePlayVars gamePlayVars;
        GameState gameState = GameState::SplashScreen_Init;
        GameCookie *cookie;

        Sounds sounds;
        Letter letters[Constants::NumberOfLetters];

        const uint16_t *palette = Palettes::Splash;     // the colours loaded (LeWord_CH.ino loads the splash's)

    public:
        void setup(GameCookie *cookie);
        void loop();

    private:
        bool setPalette(const uint16_t *palette);
        void splashScreen_Init();
        void splashScreen();
        void game_Init();
        void game();
        void pause_Init();
        void pause();
        void drawSolution();
        void drawGuesses();
        void drawKeyboard(int16_t xOffset, int16_t yOffset);
        void drawTile(int16_t x, int16_t y, char c, uint8_t background);
        void drawMessage(int16_t y, const uint8_t *image);
        void statistics_Init();
        void statistics();
        void title_Init();
        void title();
        void renderScreen();
        void renderBackground();
        void moveCursor(Direction direction);
        void drawNumber(int16_t x, int16_t y, uint16_t number);
        uint8_t textWidth(uint16_t number);
        CheckState checkWord();
};
