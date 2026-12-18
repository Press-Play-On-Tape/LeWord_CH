#pragma once

// -----------------------------------------------------------------------------
//  The words, on the SD card.
//
//  The Pokitto version kept its words in two files on its SD card
//  (original/music/LeWord00.img and 01.img) and found a guess through a table
//  of where each pair of first letters starts, built into the game. Here the
//  lists are plain text, so they can be edited:
//
//      LEWORD/ENGLISH.TXT       in a folder LEWORD at the top of the card
//      LEWORD/FRENCH.TXT
//
//  one word to a line, sorted, each a mark and five capitals: 1ABOUT is a word
//  the game may choose, 2ABAFT one you may guess but it never chooses
//  (scripts/make_words.py checks and sorts them). A guess is found by halving
//  the list, a dozen or so reads of the card, so no table is needed.
//
//  Every call reads the card over SPI1, which the screen shares: call them
//  only between gfx_wait() and the next flush (as Game::loop() runs).
// -----------------------------------------------------------------------------

#include <stdint.h>
#include "../utils/Enums.h"

namespace WordList {

    enum class Result : uint8_t {
        Found,
        NotFound,
        CardError,                  // the card did not answer: open() again
    };

    // Finds the language's list on the card (waking the card first, which can
    // take up to a second). false: no card, not FAT16/FAT32, no LEWORD folder
    // or file, or the file is not a list of words.
    bool open(GameMode mode);

    // Whether open() found the list (and nothing has failed since).
    bool isOpen();

    // A word the game may choose (marked 1), in capitals: five letters, no NUL.
    bool pickAnswer(char *word);

    // Whether five capitals are in the list (marked 1 or 2).
    Result find(const char *word);

}
