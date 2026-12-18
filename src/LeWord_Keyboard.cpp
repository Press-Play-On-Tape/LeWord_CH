#include "LeWord.h"

// ----------------------------------------------------------------------------
//  The keyboard, as the Pokitto drew it. (Its fillRect(x, y, w, h) filled
//  w x (h + 1) pixels and drawRect w + 1 x h + 1: CHGame's fill and draw w x
//  h, so the sizes here are the pixels the Pokitto covered.)
//
void Game::drawKeyboard(int16_t xOffset, int16_t yOffset) {

                                  // A  B  C  D  E  F  G  H  I  J  K  L  M  N  O   P  Q  R  S  T  U  V  W  X  Y  Z
    constexpr uint8_t key_PosX[] = { 1, 6, 4, 3, 3, 4, 5, 6, 8, 7, 8, 9, 8, 7, 9, 10, 1, 4, 2, 5, 7, 5, 2, 3, 6, 2 };
    constexpr uint8_t key_PosY[] = { 2, 3, 3, 2, 1, 2, 2, 2, 1, 2, 2, 2, 3, 3, 1,  1, 1, 1, 2, 1, 1, 3, 1, 3, 1, 3 };

    constexpr uint8_t key_Width = 10;
    constexpr uint8_t key_Height = 11;

    const uint8_t flash = PC::frameCount % Constants::Key_Flash < Constants::Key_Flash / 2 ? Colour::White : Colour::Black;

    for (uint8_t i = 0; i < 26; i++) {

        uint8_t xPos = key_PosX[i] - 1;
        uint8_t yPos = key_PosY[i] - 1;

        int16_t x = xPos * (key_Width - 1) + (key_PosY[i] >= 2 ? 4 : 0) + (key_PosY[i] == 3 ? -2 : 0) + xOffset;
        int16_t y = yPos * (key_Height - 1) + yOffset;

        switch (this->gamePlayVars.keyboard.keys[i]) {

            case KeyState::Visible:
                PD::fillRect(x + 1, y + 2, key_Width - 2, key_Height - 2, Colour::LightGrey);
                PD::drawBitmap(x, y + 1, Images::Keyboard_B[i]);
                break;

            case KeyState::WrongPosition:
                PD::fillRect(x + 1, y + 2, key_Width - 2, key_Height - 2, Colour::Orange);
                PD::drawBitmap(x, y + 1, Images::Keyboard_W[i]);
                break;

            case KeyState::Correct:
                PD::fillRect(x + 1, y + 2, key_Width - 2, key_Height - 2, Colour::Green);
                PD::drawBitmap(x, y + 1, Images::Keyboard_W[i]);
                break;

            case KeyState::Invisible:
                PD::drawBitmap(x, y + 1, Images::Keyboard_W[i]);
                break;

        }

        if (xPos == this->gamePlayVars.keyboard.xCursor && yPos == this->gamePlayVars.keyboard.yCursor) {

            PD::drawRect(x + 1, y + 2, key_Width - 2, key_Height - 2, flash);

        }

    }


    // Delete key ..

    PD::fillRect(xOffset + 1, 2 * (key_Height - 1) + 2 + yOffset, key_Width, key_Height - 2, Colour::LightGrey);
    PD::drawBitmap(xOffset, 2 * (key_Height - 1) + 1 + yOffset, Images::Keyboard_B[26]);

    if (this->gamePlayVars.keyboard.xCursor == 0 && this->gamePlayVars.keyboard.yCursor == 2) {

        PD::drawRect(xOffset + 1, yOffset + (2 * (key_Height - 1)) + 2, key_Width, key_Height - 2, flash);

    }


    // Enter Key ..

    PD::fillRect(7 * (key_Width - 1) + (key_Width - 1) + xOffset + 3, 2 * (key_Height - 1) + 2 + yOffset, key_Width + 5, key_Height - 2, Colour::LightGrey);
    PD::drawBitmap(7 * (key_Width - 1) + (key_Width - 1) + xOffset + 2, 2 * (key_Height - 1) + 1 + yOffset, Images::Keyboard_B[27]);

    if (this->gamePlayVars.keyboard.xCursor == 8 && this->gamePlayVars.keyboard.yCursor == 2) {

        PD::drawRect(7 * (key_Width - 1) + (key_Width - 1) + xOffset + 3, 2 * (key_Height - 1) + 2 + yOffset, key_Width + 5, key_Height - 2, flash);

    }


    // The frame: a line across the top and down each side to the foot of the screen.

    PD::drawFastHLine(xOffset, yOffset, 91, Colour::White);
    PD::drawFastVLine(xOffset - 1, yOffset + 1, 127 - yOffset, Colour::White);
    PD::drawFastVLine(xOffset + 91, yOffset + 1, 127 - yOffset, Colour::White);

}
