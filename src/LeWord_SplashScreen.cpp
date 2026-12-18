#include "LeWord.h"


// ----------------------------------------------------------------------------
//  The Press Play On Tape splash: Regicide's (which is Scrambler's, from Dark
//  Trails): its pictures and animation, in the screen's pixels and its own
//  palette (Palettes::Splash, loaded in setup()). The game's palette comes in
//  when it is left (Title_Init).
//
void Game::splashScreen_Init() {

    this->splashScreenVars.buttonCounter = 0;
    this->gameState = GameState::SplashScreen;

}

void Game::splashScreen() {

    // A button counter that stops you skipping straight over the splash ..

    if (this->splashScreenVars.buttonCounter > 0) this->splashScreenVars.buttonCounter--;

    bool justPressed = (this->splashScreenVars.buttonCounter > 0 ? false : PC::buttons.pressed(BTN_A) || PC::buttons.pressed(BTN_B) || PC::buttons.pressed(BTN_C));

    if (justPressed) {

        rndSeed(micros() ^ PC::frameCount);

        for (uint8_t i = 0; i < Constants::NumberOfLetters; i++) {
            this->letters[i].init();
        }

        this->gameState = GameState::Title_Init;
        return;

    }


    //  Render the state ..

    constexpr int16_t CentreY = 32;

    PD::drawBitmap(32, CentreY + 17, Images::Splash_PPOT);

    uint8_t y = 17;

    // Regicide ran at 30 frames a second, this at 40: the same pace.

    switch ((PC::frameCount * 3 / 4) % 48) {

        case 12 ... 23:
            y = 30;
            [[fallthrough]];

        case 0 ... 11:
            PD::drawBitmap(91, CentreY + 25, Images::Splash_Arrow);
            break;

        case 24 ... 35:
            y = 31;
            break;

        default: // 36 ... 47:
            y = 32;
            break;

    }

    // At y = 17 the dot sits on the tape's border, so it is not drawn.

    if (y != 17) gfx_pixel(52, CentreY + y, Palettes::SplashColour::White);

    if (y % 2 == 0) {
        PD::drawBitmap(45, CentreY + 28, Images::Splash_Spindle);
    }

}
