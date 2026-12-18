#include "LeWord.h"

using namespace Layout;

void Game::title_Init() {

    this->gameState = GameState::Title;

    titleScreenVars.delay = rnd(16, 48);
    titleScreenVars.frameIndex = 0;
    titleScreenVars.noWords = 0;

}


// ----------------------------------------------------------------------------
//  Handle state updates ..
//
void Game::title() {

    if (titleScreenVars.noWords > 0) titleScreenVars.noWords--;

    if (PC::buttons.pressed(BTN_A)) {

        switch (titleScreenVars.index) {

            case TitleScreenMode::English:
            case TitleScreenMode::French:

                this->gamePlayVars.mode = titleScreenVars.index == TitleScreenMode::English ? GameMode::English : GameMode::French;

                // The words are on the SD card: find the language's list first.

                if (WordList::open(this->gamePlayVars.mode)) {

                    this->cookie->setMode(this->gamePlayVars.mode);
                    this->gameState = GameState::Game_Init;
                    this->sounds.muteTheme();

                }
                else {

                    titleScreenVars.noWords = Constants::NoWords_Frames;

                }
                break;

            case TitleScreenMode::EnglishStats:
                this->gamePlayVars.mode = GameMode::English;
                this->statisticsScreenVars.numberOfAttempts = 7;
                this->gameState = GameState::Stats_Init;
                break;

            case TitleScreenMode::FrenchStats:
                this->gamePlayVars.mode = GameMode::French;
                this->statisticsScreenVars.numberOfAttempts = 7;
                this->gameState = GameState::Stats_Init;
                break;

            default: break;

        }

    }

    if (PC::buttons.pressed(BTN_LEFT)) {

        if (titleScreenVars.index != TitleScreenMode::English) {

            titleScreenVars.index--;

        }

    }

    if (PC::buttons.pressed(BTN_RIGHT)) {

        if (titleScreenVars.index != TitleScreenMode::SoundEffects) {

             titleScreenVars.index++;

        }

    }

    if (PC::buttons.pressed(BTN_UP)) {

        switch (titleScreenVars.index) {

            case TitleScreenMode::EnglishStats:
                titleScreenVars.index = TitleScreenMode::English;
                break;

            case TitleScreenMode::FrenchStats:
                titleScreenVars.index = TitleScreenMode::French;
                break;

            case TitleScreenMode::SoundEffects:

                this->cookie->sfx--;
                this->cookie->saveCookie();
                this->sounds.playTheme(this->cookie->track, this->cookie->sfx);
                break;

            default: break;

        }

    }
    else if (PC::buttons.pressed(BTN_DOWN)) {

        switch (titleScreenVars.index) {

            case TitleScreenMode::English:
                titleScreenVars.index = TitleScreenMode::EnglishStats;
                break;

            case TitleScreenMode::French:
                titleScreenVars.index = TitleScreenMode::FrenchStats;
                break;

            case TitleScreenMode::FrenchStats:
                titleScreenVars.index = TitleScreenMode::SoundEffects;
                break;

            case TitleScreenMode::SoundEffects:

                this->cookie->sfx++;
                this->cookie->saveCookie();
                this->sounds.playTheme(this->cookie->track, this->cookie->sfx);
                break;

            default: break;

        }

    }


    // Now and then one of the title's letters turns over ..

    uint8_t indexes[6] = { 0, 0, 0, 0, 0, 0, };

    if (titleScreenVars.delay == 0) {

        indexes[titleScreenVars.charIndex] = titleScreenVars.frameIndex - 1;

    }
    else {

        titleScreenVars.delay--;

        if (titleScreenVars.delay == 0) {

            titleScreenVars.charIndex = rnd(0, 6);
            titleScreenVars.frameIndex = 19;

        }

    }


    //  Render the state ..

    const int16_t x = Screen_X;
    const int16_t y = Screen_Y;

    PD::drawBitmap(x + 5, y + 26, Images::TitleScreen_L[indexes[0]]);
    PD::drawBitmap(x + 22, y + 26, Images::TitleScreen_E[indexes[1]]);
    PD::drawBitmap(x + 39, y + 26, Images::TitleScreen_W[indexes[2]]);
    PD::drawBitmap(x + 56, y + 26, Images::TitleScreen_O[indexes[3]]);
    PD::drawBitmap(x + 73, y + 26, Images::TitleScreen_R[indexes[4]]);
    PD::drawBitmap(x + 90, y + 26, Images::TitleScreen_D[indexes[5]]);

    PD::drawBitmap(x, y + 57, titleScreenVars.index != TitleScreenMode::SoundEffects ? Images::TitleScreen_Lower : Images::TitleScreen_Lower_Inactive);

    switch (titleScreenVars.index) {

        case TitleScreenMode::English:
            PD::drawBitmap(x + 7, y + 57, Images::Pointer);
            break;

        case TitleScreenMode::French:
            PD::drawBitmap(x + 65, y + 57, Images::Pointer);
            break;

        case TitleScreenMode::EnglishStats:
            PD::drawBitmap(x + 7, y + 67, Images::Pointer);
            break;

        case TitleScreenMode::FrenchStats:
            PD::drawBitmap(x + 65, y + 67, Images::Pointer);
            break;

        default: break;

    }

    const bool soundSelected = titleScreenVars.index == TitleScreenMode::SoundEffects;

    switch (this->cookie->sfx) {

        case SoundSettings::Music:
            PD::drawBitmap(x + 89, y + 79, soundSelected ? Images::Sound_Music_White : Images::Sound_Music_Inactive);
            break;

        case SoundSettings::SFX:
            PD::drawBitmap(x + 89, y + 79, soundSelected ? Images::Sound_SFX_White : Images::Sound_SFX_Inactive);
            break;

        case SoundSettings::Both:
            PD::drawBitmap(x + 89, y + 79, soundSelected ? Images::Sound_Both_White : Images::Sound_Both_Inactive);
            break;

        default:
            PD::drawBitmap(x + 89, y + 79, soundSelected ? Images::Sound_None_White : Images::Sound_None_Inactive);
            break;

    }

    if (titleScreenVars.noWords > 0) {

        const uint8_t *message = this->gamePlayVars.mode == GameMode::English ? Images::NoWords_EN : Images::NoWords_FR;
        PD::drawBitmap((128 - PD::width(message)) / 2, NoWords_Y, message);

    }

    if (titleScreenVars.frameIndex > 0) {

        titleScreenVars.frameIndex--;

        if (titleScreenVars.frameIndex == 0) {

            titleScreenVars.delay = rnd(32, 200);

        }

    }

}
