#include "LeWord.h"

using namespace Layout;

void Game::statistics_Init() {

    this->statisticsScreenVars.reset();
    this->gamePlayVars.cancelButton = 0;
    this->gameState = GameState::Stats;

}


// ----------------------------------------------------------------------------
//  Handle state updates ..
//
void Game::statistics() {

    uint16_t gamesWon = 0;
    uint16_t gamesPlayed = 0;
    uint16_t currentStreak = 0;
    uint16_t maxStreak = 0;
    uint16_t percent = 0;

    if (this->gamePlayVars.mode == GameMode::English) {

        gamesWon = this->cookie->gamesWon_EN;
        gamesPlayed = this->cookie->gamesPlayed_EN;
        currentStreak = this->cookie->currentStreak_EN;
        maxStreak = this->cookie->maxStreak_EN;

    }
    else {

        gamesWon = this->cookie->gamesWon_FR;
        gamesPlayed = this->cookie->gamesPlayed_FR;
        currentStreak = this->cookie->currentStreak_FR;
        maxStreak = this->cookie->maxStreak_FR;

    }

    percent = (gamesPlayed == 0 ? 0 : ((uint32_t)gamesWon * 100) / gamesPlayed);

    if (PC::buttons.pressed(BTN_A)) {

        switch (this->statisticsScreenVars.mode) {

            case StatisticsMode::PageOne:
                this->statisticsScreenVars.mode = StatisticsMode::PageTwo;
                break;

            case StatisticsMode::PageTwo:
                this->gameState = GameState::Title_Init;
                break;

        }

    }


    // Hold B to clear this language's statistics ..

    if (PC::buttons.repeat(BTN_B, 1)) {

        this->gamePlayVars.cancelButton++;

        if (this->gamePlayVars.cancelButton == Constants::Hold_To_Quit) {
            this->cookie->initialise(this->gamePlayVars.mode);
        }

    }
    else {

        this->gamePlayVars.cancelButton = 0;

    }


    //  Render the state ..

    const int16_t x = Screen_X;
    const int16_t y = Screen_Y;
    const bool english = this->gamePlayVars.mode == GameMode::English;

    PD::drawBitmap(x, y + 9, english ? Images::Statistics_Header_EN : Images::Statistics_Header_FR);

    switch (this->statisticsScreenVars.mode) {

        case StatisticsMode::PageOne:

            PD::drawBitmap(x, y + 22, english ? Images::Statistics_EN : Images::Statistics_FR);

            drawNumber(x + 16, y + 29, gamesPlayed);
            drawNumber(x + 71, y + 29, percent);
            drawNumber(x + 16, y + 54, currentStreak);
            drawNumber(x + 71, y + 54, maxStreak);

            break;

        case StatisticsMode::PageTwo:

            PD::drawBitmap(x + 2, y + 29, Images::Statistics_Vert);

            for (uint8_t i = 0; i < 6; i++) {

                uint8_t width = this->cookie->getPercent(this->gamePlayVars.mode, i);
                uint16_t val = this->cookie->getPercentVal(this->gamePlayVars.mode, i);
                uint8_t textWidth = this->textWidth(val);

                if (val != 0 && textWidth > width) width = textWidth + 1;

                PD::fillRect(x + 12, y + 29 + (i * 8), width == 0 ? 1 : width, 7,
                             i + 1 == this->statisticsScreenVars.numberOfAttempts ? Colour::Orange : Colour::DarkGrey);

                if (val > 0) {

                    // The count, in the bar at its right-hand end ..

                    uint8_t digits[5];
                    uint16_t v = val;

                    for (uint8_t j = 0; j < 5; j++) {
                        digits[j] = v % 10;
                        v /= 10;
                    }

                    bool firstDigitRendered = false;

                    for (int8_t j = 4; j >= 0; j--) {

                        if (digits[j] != 0 || firstDigitRendered || j == 0) {

                            PD::drawBitmap(x + 12 + width - (j * 4) - 5, y + 29 + (i * 8), Images::Stats[digits[j]]);
                            firstDigitRendered = true;

                        }

                    }

                }

            }

            break;

    }

}


// A number of three figures or more (the Pokitto printed 000 - 999 in its font),
// in the Digit_* sprites, a figure every 7 pixels.
void Game::drawNumber(int16_t x, int16_t y, uint16_t number) {

    uint8_t digits[5];
    uint8_t n = 0;

    do {
        digits[n++] = number % 10;
        number /= 10;
    } while (number > 0);

    while (n < 3) digits[n++] = 0;

    for (int8_t j = n - 1; j >= 0; j--) {

        PD::drawBitmap(x, y, Images::Digits[digits[j]]);
        x += 7;

    }

}

uint8_t Game::textWidth(uint16_t number) {

    if (number >= 10000) return 5 * 4;
    if (number >= 1000) return 4 * 4;
    if (number >= 100) return 3 * 4;
    if (number >= 10) return 2 * 4;
    if (number >= 1) return 1 * 4;
    return 0;

}
