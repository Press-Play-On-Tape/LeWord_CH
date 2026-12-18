#pragma once

#include <stdint.h>

#define COOKIE_INITIALISED 47

namespace Constants {

    // The keyboard: Key_Map[row][column] is the letter (0 = A), 26 delete and
    // 27 enter, 255 none.
    constexpr uint8_t Key_Map[3][10] = {
        { 16, 22,  4, 17, 19, 24, 20,  8, 14,  15, },
        {  0, 18,  3,  5,  6,  7,  9, 10, 11, 255},
        { 26, 25, 23,  2, 21,  1, 13, 12, 27, 255  }
        };

    constexpr int8_t shake[] = { 0, 1, 2, 1, 0, -1, -2, -1, 0, 1, 2, 1, 0, -1, -2, -1, };
    constexpr uint16_t Key_Flash = 32;
    constexpr uint8_t NumberOfLetters = 14;       // drifting behind the screens

    constexpr uint8_t Hold_To_Quit = 64;          // frames B is held to give up a word / clear the statistics
    constexpr uint8_t Hold_For_Title = 16;        // frames C is held on the music menu to go to the title
    constexpr uint8_t NoWords_Frames = 160;       // the title's "no word list" message, 4 s

}


// -----------------------------------------------------------------------------
//  Where things are on CHGame's 128 x 128 screen.
//
//  LeWord's Pokitto screen was 110 x 88. The title, the statistics and the
//  music menu are drawn as they were, moved by (Screen_X, Screen_Y) to the
//  middle. The play screen is laid out again: all six rows of guesses and the
//  keyboard fit at once, so it no longer scrolls or hides the keyboard.
// -----------------------------------------------------------------------------

namespace Layout {

    constexpr int16_t Screen_X = 9;               // (128 - 110) / 2
    constexpr int16_t Screen_Y = 20;              // (128 - 88) / 2

    // The guesses: six rows of five squares.
    constexpr int16_t Guess_Size = 12;            // a square (the Pokitto's were 10)
    constexpr int16_t Guess_Spacing = 14;         // from one square to the next, across and down
    constexpr int16_t Guess_Left = (128 - (5 * Guess_Spacing - 2)) / 2;
    constexpr int16_t Guess_Top = 2;
    constexpr int16_t Letter_X = 3;               // the letter in its square
    constexpr int16_t Letter_Y = 3;

    // The keyboard (its top line) and what shows in its place after a guess.
    constexpr int16_t Keyboard_X = 18;            // (128 - 91) / 2
    constexpr int16_t Keyboard_Y = 88;
    constexpr int16_t Message_Y = 93;             // "Not in list", "The word was:" ...
    constexpr int16_t Solution_Y = 106;           // ... and the word

    // The title's "no word list on the SD card".
    constexpr int16_t NoWords_Y = 108;           // under the sound setting

}
