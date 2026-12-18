#include "LeWord.h"

void Game::moveCursor(Direction direction) {

    KeyboardVars &keyboard = this->gamePlayVars.keyboard;

    // The top row has ten keys, the others nine (delete and enter at the ends of the last).

    const uint8_t lastKey = keyboard.yCursor == 0 ? 9 : 8;

    switch (direction) {

        case Direction::Right:

            keyboard.xCursor = keyboard.xCursor < lastKey ? keyboard.xCursor + 1 : 0;
            break;

        case Direction::Left:

            keyboard.xCursor = keyboard.xCursor > 0 ? keyboard.xCursor - 1 : lastKey;
            break;

        case Direction::Down:

            if (keyboard.yCursor < 2) {

                if (keyboard.xCursor == 9) keyboard.xCursor--;
                keyboard.yCursor++;

            }
            break;

        case Direction::Up:

            // (On the Pokitto, UP from the top row hid the keyboard, to see
            // the guesses scrolled under it. Here they all fit.)

            if (keyboard.yCursor > 0) {

                keyboard.yCursor--;

            }
            break;

    }

}

CheckState Game::checkWord() {

    const uint8_t row = this->gamePlayVars.guesses.yCursor;
    GuessState *state = this->gamePlayVars.guesses.state[row];

    char guessWord[5];
    char answer[5];

    for (uint8_t i = 0; i < 5; i++) {
        guessWord[i] = this->gamePlayVars.guesses.chars[row][i];
        answer[i] = this->gamePlayVars.selectedWord[i];
        state[i] = GuessState::Incorrect;
    }


    // Is the word correct?

    bool isCorrectWord = true;

    for (uint8_t i = 0; i < 5; i++) {
        if (guessWord[i] != answer[i]) {
            isCorrectWord = false;
        }
    }

    if (isCorrectWord) {

        for (uint8_t i = 0; i < 5; i++) {
            state[i] = GuessState::Correct;
        }

        return CheckState::CorrectWord;

    }


    // QWERT?

    if (guessWord[0] == 'Q' && guessWord[1] == 'W' && guessWord[2] == 'E' && guessWord[3] == 'R' && guessWord[4] == 'T') {

        return CheckState::InvalidWord_Hanski;

    }


    // Is it a word? Look it up on the SD card (again after opening the list
    // afresh, if the card did not answer: it may have been put back).

    WordList::Result found = WordList::find(guessWord);

    if (found == WordList::Result::CardError && WordList::open(this->gamePlayVars.mode)) {
        found = WordList::find(guessWord);
    }

    switch (found) {

        case WordList::Result::NotFound:
            return CheckState::InvalidWord;

        case WordList::Result::CardError:
            return CheckState::NoWords;

        default: break;

    }


    // A real word! Which letters are right?

    for (uint8_t i = 0; i < 5; i++) {

        if (guessWord[i] == answer[i]) {
            state[i] = GuessState::Correct;
            answer[i] = ' ';
        }

    }

    for (uint8_t i = 0; i < 5; i++) {

        if (guessWord[i] != this->gamePlayVars.selectedWord[i]) {

            for (uint8_t j = 0; j < 5; j++) {

                if (state[j] != GuessState::Correct && guessWord[i] == answer[j]) {

                    state[i] = GuessState::WrongPosition;
                    answer[j] = ' ';
                    break;

                }

            }

        }

    }


    // If the letter is not found but already exists, we cannot remove it from the keyboard ..

    for (uint8_t i = 0; i < 5; i++) {

        if (state[i] == GuessState::Incorrect) {

            for (uint8_t j = 0; j < 5; j++) {

                if (guessWord[i] == this->gamePlayVars.selectedWord[j]) {

                    state[i] = GuessState::Duplicate;

                }

            }

        }

    }


    // Disable the keys for letters not found in solution ..

    uint8_t letterCount = 0;

    for (uint8_t i = 0; i < 5; i++) {

        KeyState &key = this->gamePlayVars.keyboard.keys[guessWord[i] - 'A'];

        switch (state[i]) {

            case GuessState::Incorrect:
                key = KeyState::Invisible;
                break;

            case GuessState::Correct:
                key = KeyState::Correct;
                letterCount++;
                break;

            case GuessState::WrongPosition:
                if (key == KeyState::Visible) {
                    key = KeyState::WrongPosition;
                }
                letterCount++;
                break;

            default: break;

        }

    }


    // Clear duplicate marks ..

    for (uint8_t j = 0; j < 5; j++) {

        if (state[j] == GuessState::Duplicate) {

            state[j] = GuessState::Incorrect;

        }

    }


    // Play tune ..

    switch (letterCount) {

        case 1:
            this->sounds.playSoundEffect(Sounds::Effects::Ding_00, this->cookie->sfx);
            break;

        case 2:
            this->sounds.playSoundEffect(Sounds::Effects::Ding_01, this->cookie->sfx);
            break;

        case 3:
            this->sounds.playSoundEffect(Sounds::Effects::Ding_02, this->cookie->sfx);
            break;

        case 4:
            this->sounds.playSoundEffect(Sounds::Effects::Ding_03, this->cookie->sfx);
            break;

    }

    return CheckState::RealWord;

}
