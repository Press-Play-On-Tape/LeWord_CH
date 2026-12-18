#include "LeWord.h"

bool GameCookie::dirty = false;

void Game::setup(GameCookie *cookie) {

    this->cookie = cookie;
    this->sounds.begin();

    for (uint8_t i = 0; i < Constants::NumberOfLetters; i++) {
        this->letters[i].init();
    }

}


// ----------------------------------------------------------------------------
//  Each kind of screen has its palette (Palettes.h). Changing it, the frame is
//  left black: true if it changed, and the screen waits for the next frame.
//
bool Game::setPalette(const uint16_t *palette) {

    if (this->palette == palette) return false;

    this->palette = palette;
    pal::init(palette);
    pal::setCycling(false);             // 14 and 15 are the game's colours, not FX_A / FX_B
    PD::clear(Colour::Black);
    return true;

}

void Game::loop() {

    PC::buttons.pollButtons();
    PD::clear(Colour::Black);

    switch (this->gameState) {

        case GameState::SplashScreen_Init:

            this->splashScreen_Init();
            [[fallthrough]];

        case GameState::SplashScreen:

            this->splashScreen();
            break;

        case GameState::Title_Init:

            if (this->setPalette(Palettes::Game)) break;
            this->sounds.playTheme(this->cookie->track, this->cookie->sfx);
            this->title_Init();
            this->gameState = GameState::Title;
            [[fallthrough]];

        case GameState::Title:

            this->renderBackground();
            this->title();
            break;

        case GameState::Game_Init:

            if (this->setPalette(Palettes::Game)) break;
            this->game_Init();                  // Game_Play; or the title if the card has gone
            if (this->gameState != GameState::Game_Play) break;
            [[fallthrough]];

        case GameState::Game_Play:

            if (this->setPalette(Palettes::Game)) break;
            this->renderBackground();
            this->game();
            break;

        case GameState::Pause_Init:

            if (this->setPalette(Palettes::Tapes)) break;
            this->pause_Init();
            this->gameState = GameState::Pause;
            [[fallthrough]];

        case GameState::Pause:

            this->renderBackground();
            this->pause();
            break;

        case GameState::Stats_Init:

            if (this->setPalette(Palettes::Game)) break;
            this->statistics_Init();
            [[fallthrough]];

        case GameState::Stats:

            this->renderBackground();
            this->statistics();
            break;

    }

}

void Game::renderBackground() {

    for (uint8_t i = 0; i < Constants::NumberOfLetters; i++) {

        Letter &letter = this->letters[i];

        bool move = false;

        switch (letter.speed) {

            case 0:
                move = true;
                break;

            case 1:
                move = PC::frameCount % 3 <= 1;
                break;

            case 2:
                move = PC::frameCount % 2 == 0;
                break;

        }

        switch (letter.direction) {

            case Direction::Left:

                if (move) letter.x--;
                if (letter.x < -32) letter.respawn();
                break;

            default:

                if (move) letter.x++;
                if (letter.x > 128) letter.respawn();
                break;

        }

        PD::drawBitmap(letter.x, letter.y, Images::Letters[letter.image]);

    }

}
