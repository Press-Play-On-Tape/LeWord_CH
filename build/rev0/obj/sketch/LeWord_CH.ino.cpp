#include <Arduino.h>
#line 1 "/Users/simonholmes/projects/LeWord_CH/LeWord_CH.ino"
// LeWord, for CHGame.
//
// Guess the five-letter word in six tries, in English or French: after each
// guess its letters turn green (in the word, in that place) or orange (in
// the word, elsewhere). The original is Press Play On Tape's Pokitto game
// (its files are kept in original/).
//
// The words are on the SD card: copy sdcard/LEWORD to the top of a FAT32 or
// FAT16 card (src/words/WordList.h). The art is in art/*.png: edit those,
// then run python3 scripts/make_art.py to rebuild src/images/Sprites.*.

// Arduino finds libraries from the sketch's own includes, so each is named here.
#include <CHGame.h>
#include <CHGfx.h>
#include <SdSpi.h>
#include <Fat.h>

#include "src/LeWord.h"
#include "src/utils/GameCookie.h"
#include "src/utils/Palettes.h"

Game game;
GameCookie cookie;

void setup() {

    chgame.boot();
    dbg::begin("LEWD 1.0");
    gfx_begin(GFX_DIV2, GFX_12BPP);
    pal::init(Palettes::Splash);        // the splash's own colours; the game's come in after it
    pal::setCycling(false);             // 14 and 15 are the game's colours, not FX_A/FX_B
    chgame.setFrameRate(40);            // the Pokitto's rate: the game counts frames

    cookie.load();
    game.setup(&cookie);

}

void loop() {

    dbg::poll();
    if (!chgame.nextFrame()) return;
    chgame.pollButtons();

    pal::tick();
    audio::update();
    gfx_wait();                         // the last frame has gone: draw this one (and read the SD card)
    cookie.flush();                     // a changed save is written here, clear of the flush
    pal::commit();

    game.loop();                        // the original game updates and draws in one pass

    gfx_flushAsync();

}
