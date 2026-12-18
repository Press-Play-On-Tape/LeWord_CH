#include "LeWord.h"

using namespace Layout;


void Game::game_Init() {

    this->gamePlayVars.checkState = CheckState::Normal;
    this->gamePlayVars.cancelButton = 0;
    this->gamePlayVars.showInvalidWord_Count = 0;
    this->gamePlayVars.keyboard.reset();
    this->gamePlayVars.guesses.reset();

    this->gameState = GameState::Game_Play;


    // Pick a random word from the SD card's list (the title has opened it) ..

    if (!WordList::pickAnswer(this->gamePlayVars.selectedWord)) {

        // The card has gone since: try it again, else back to the title, which says so.

        if (!WordList::open(this->gamePlayVars.mode) || !WordList::pickAnswer(this->gamePlayVars.selectedWord)) {

            this->title_Init();
            this->titleScreenVars.noWords = Constants::NoWords_Frames;
            this->sounds.playTheme(this->cookie->track, this->cookie->sfx);

        }

    }

}

void Game::game() {


    // Hold B to give up the word ..

    if (PC::buttons.repeat(BTN_B, 1)) {

        this->gamePlayVars.cancelButton++;

        if (this->gamePlayVars.cancelButton == Constants::Hold_To_Quit) {
            this->gamePlayVars.checkState = CheckState::Quit;
        }

    }
    else {

        this->gamePlayVars.cancelButton = 0;

    }


    // Pause: the music menu ..

    if (PC::buttons.released(BTN_C)) {

        this->gameState = GameState::Pause_Init;

    }


    switch (this->gamePlayVars.checkState) {

        case CheckState::InvalidWord:
        case CheckState::InvalidWord_Hanski:
        case CheckState::NoWords:
            if (PC::buttons.pressed(BTN_A) || PC::buttons.pressed(BTN_B)) {
                this->gamePlayVars.checkState = CheckState::Normal;
            }
            break;

        case CheckState::CorrectWord:
            if (PC::buttons.pressed(BTN_A) || PC::buttons.pressed(BTN_B)) {
                this->cookie->increaseCorrectWords(this->gamePlayVars.mode, this->gamePlayVars.guesses.yCursor);
                this->statisticsScreenVars.numberOfAttempts = this->gamePlayVars.guesses.yCursor + 1;
                this->gameState = GameState::Stats_Init;
            }
            break;

        case CheckState::TooManyAttempts:
            if (PC::buttons.pressed(BTN_A) || PC::buttons.pressed(BTN_B)) {
                this->cookie->resetWiningStreak(this->gamePlayVars.mode);
                this->statisticsScreenVars.numberOfAttempts = 7;
                this->gameState = GameState::Stats_Init;
            }
            break;

        case CheckState::Quit:
            if (PC::buttons.pressed(BTN_A) || (PC::buttons.pressed(BTN_B))) {
                if (this->gamePlayVars.guesses.yCursor > 0) this->cookie->resetWiningStreak(this->gamePlayVars.mode);
                this->statisticsScreenVars.numberOfAttempts = 7;
                this->gameState = GameState::Stats_Init;
            }
            break;

        default:

            if (PC::buttons.pressed(BTN_LEFT))   moveCursor(Direction::Left);
            if (PC::buttons.pressed(BTN_RIGHT))  moveCursor(Direction::Right);
            if (PC::buttons.pressed(BTN_UP))     moveCursor(Direction::Up);
            if (PC::buttons.pressed(BTN_DOWN))   moveCursor(Direction::Down);

            if (PC::buttons.pressed(BTN_B)) {

                if (this->gamePlayVars.guesses.xCursor > 0) {

                    this->gamePlayVars.guesses.xCursor--;
                    this->gamePlayVars.guesses.chars[this->gamePlayVars.guesses.yCursor][this->gamePlayVars.guesses.xCursor] = ' ';
                    this->gamePlayVars.guesses.state[this->gamePlayVars.guesses.yCursor][this->gamePlayVars.guesses.xCursor] = GuessState::Dashed;

                }

            }

            if (PC::buttons.pressed(BTN_A)) {

                if (this->gamePlayVars.keyboard.xCursor == 0 && this->gamePlayVars.keyboard.yCursor == 2) {

                    // Delete ..

                    if (this->gamePlayVars.guesses.xCursor > 0) {

                        this->gamePlayVars.guesses.xCursor--;
                        this->gamePlayVars.guesses.chars[this->gamePlayVars.guesses.yCursor][this->gamePlayVars.guesses.xCursor] = ' ';
                        this->gamePlayVars.guesses.state[this->gamePlayVars.guesses.yCursor][this->gamePlayVars.guesses.xCursor] = GuessState::Dashed;

                    }

                }
                else if (this->gamePlayVars.keyboard.xCursor == 8 && this->gamePlayVars.keyboard.yCursor == 2) {

                    // Enter: are there any spaces?

                    bool hasSpace = false;

                    for (uint8_t i = 0; i < 5; i++) {

                        if (this->gamePlayVars.guesses.chars[this->gamePlayVars.guesses.yCursor][i] == ' ') {

                            hasSpace = true;
                            break;

                        }

                    }

                    if (!hasSpace) {

                        this->gamePlayVars.checkState = checkWord();

                        switch (this->gamePlayVars.checkState) {

                            case CheckState::CorrectWord:
                                this->sounds.playSoundEffect(Sounds::Effects::Success, this->cookie->sfx);
                                this->gamePlayVars.showInvalidWord_Count = 19;
                                break;

                            case CheckState::InvalidWord:
                            case CheckState::InvalidWord_Hanski:
                            case CheckState::NoWords:
                                this->gamePlayVars.showInvalidWord_Count = 15;
                                break;

                            case CheckState::RealWord:

                                if (this->gamePlayVars.guesses.yCursor == 5) {

                                    this->gamePlayVars.checkState = CheckState::TooManyAttempts;

                                }
                                else {

                                    this->gamePlayVars.guesses.xCursor = 0;
                                    this->gamePlayVars.guesses.yCursor = this->gamePlayVars.guesses.yCursor + 1;

                                }
                                break;

                            default: break;

                        }

                    }

                }
                else {

                    // A letter ..

                    if (this->gamePlayVars.guesses.xCursor < 5) {

                        this->gamePlayVars.guesses.chars[this->gamePlayVars.guesses.yCursor][this->gamePlayVars.guesses.xCursor] = 65 + Constants::Key_Map[this->gamePlayVars.keyboard.yCursor][this->gamePlayVars.keyboard.xCursor];
                        this->gamePlayVars.guesses.xCursor++;

                        if (this->gamePlayVars.guesses.xCursor == 5) {

                            this->gamePlayVars.keyboard.xCursor = 8;
                            this->gamePlayVars.keyboard.yCursor = 2;

                        }

                    }

                }

            }

            break;

    }

    this->renderScreen();


    // Housekeeping ..

    if (this->gamePlayVars.showInvalidWord_Count > 0 && PC::frameCount % 2 == 0) this->gamePlayVars.showInvalidWord_Count--;

}


void Game::renderScreen() {

    drawGuesses();

    const bool english = this->gamePlayVars.mode == GameMode::English;

    switch (this->gamePlayVars.checkState) {

        case CheckState::InvalidWord:
            drawMessage(Message_Y, english ? Images::InvalidWord_EN : Images::InvalidWord_FR);
            break;

        case CheckState::InvalidWord_Hanski:
            drawMessage(Message_Y, Images::InvalidWord_EN_Hanski);
            break;

        case CheckState::NoWords:
            drawMessage(Message_Y, english ? Images::NoWords_EN : Images::NoWords_FR);
            break;

        case CheckState::CorrectWord:
            drawMessage(Message_Y, english ? Images::Correct_EN : Images::Correct_FR);
            break;

        case CheckState::TooManyAttempts:
            drawMessage(Message_Y, english ? Images::TooManyAttempts_EN : Images::TooManyAttempts_FR);
            drawSolution();
            break;

        case CheckState::Quit:
            drawMessage(Message_Y, english ? Images::Quit_EN : Images::Quit_FR);
            drawSolution();
            break;

        default:
            drawKeyboard(Keyboard_X, Keyboard_Y);
            break;

    }

}

void Game::drawMessage(int16_t y, const uint8_t *image) {

    PD::drawBitmap((128 - PD::width(image)) / 2, y, image);

}


// A square of the guesses: its colour (Colour::..., or 255 for none) and letter.
void Game::drawTile(int16_t x, int16_t y, char c, uint8_t background) {

    if (background != 255) {
        PD::fillRect(x, y, Guess_Size, Guess_Size, background);
    }

    if (c >= 'A' && c <= 'Z') {
        PD::drawBitmap(x + Letter_X, y + Letter_Y, Images::Tile_Letters[c - 'A']);
    }

}

void Game::drawSolution() {

    for (uint8_t x = 0; x < 5; x++) {

        drawTile(Guess_Left + (x * Guess_Spacing), Solution_Y, this->gamePlayVars.selectedWord[x], Colour::Green);

    }

}


// All six rows: the guesses so far, the one being typed and the empty ones to come.
void Game::drawGuesses() {

    for (uint8_t y = 0; y < 6; y++) {


        // Animate last row?

        int8_t xMove = 0;
        int8_t yMove[5] = { 0, 0, 0, 0, 0 };

        if (y == this->gamePlayVars.guesses.yCursor) {

            const uint8_t count = this->gamePlayVars.showInvalidWord_Count;

            switch (this->gamePlayVars.checkState) {

                case CheckState::InvalidWord:
                case CheckState::InvalidWord_Hanski:
                case CheckState::NoWords:

                    if (count > 0) {
                        xMove = Constants::shake[count];
                    }
                    break;

                case CheckState::CorrectWord:

                    // A wave along the word ..

                    for (uint8_t i = 0; i < 5; i++) {
                        if (count > i && count < 15 + i) yMove[i] = Constants::shake[count - i];
                    }
                    break;

                default: break;

            }

        }


        // Render words ..

        for (uint8_t x = 0; x < 5; x++) {

            const int16_t left = Guess_Left + (x * Guess_Spacing) + xMove;
            const int16_t top = Guess_Top + (y * Guess_Spacing) + yMove[x];
            const char c = this->gamePlayVars.guesses.chars[y][x];

            switch (this->gamePlayVars.guesses.state[y][x]) {

                case GuessState::Correct:
                    drawTile(left, top, c, Colour::Green);
                    break;

                case GuessState::WrongPosition:
                    drawTile(left, top, c, Colour::Orange);
                    break;

                case GuessState::Dashed:
                    drawTile(left, top, c, 255);
                    PD::drawFastHLine(left, top + Guess_Size - 1, Guess_Size, Colour::DarkGrey);
                    break;

                default:
                    drawTile(left, top, c, 255);
                    break;

            }

        }

    }

}
