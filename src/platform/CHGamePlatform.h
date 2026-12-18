#pragma once

// -----------------------------------------------------------------------------
//  The parts of the Pokitto library LeWord used, rebuilt on CHGame's.
//
//  LeWord ran in the Pokitto's MODE13, 110 x 88, which fits inside CHGame's
//  128 x 128 at the same scale: the title, statistics and music screens are
//  drawn as they were, moved to the middle of the screen (Layout in
//  src/utils/Constants.h). The play screen is laid out again, to use the
//  extra room. Everything here draws in the screen's own pixels.
// -----------------------------------------------------------------------------

#include <Arduino.h>
#include <CHGame.h>

#define BTN_LEFT    0
#define BTN_UP      1
#define BTN_RIGHT   2
#define BTN_DOWN    3
#define BTN_A       4
#define BTN_B       5
#define BTN_C       6
#define NUM_BTN     7

namespace CHGamePlatform {

    // The Pokitto's buttons: a count of the frames each has been held
    // (0 = up, 1 = went down this poll, 0xFFFF = came up this poll).
    // C is START or SELECT.
    class Buttons {

        public:

            void pollButtons();

            bool pressed(uint8_t b) const                   { return states[b] == 1; }
            bool released(uint8_t b) const                  { return states[b] == 0xFFFF; }
            bool held(uint8_t b, uint16_t frames) const     { return states[b] == frames + 1; }

            // As the Pokitto's: every frame held (period 0 or 1), else on the 1st, (period + 1)th ... frame.
            bool repeat(uint8_t b, uint16_t period) const {
                if (states[b] == 0 || states[b] == 0xFFFF) return false;
                return period <= 1 || states[b] % period == 1;
            }

        private:

            uint16_t states[NUM_BTN] = {};

    };

    struct Core {

        static Buttons buttons;
        static uint32_t &frameCount;

    };

    class Display {

        public:

            static void clear(uint8_t c = 0)                { gfx_clear(c); }

            // A sprite (src/images/Sprites.h) at a place on the screen.
            static void drawBitmap(int16_t x, int16_t y, const uint8_t *image) { sprite4(image, x, y); }

            // ... with its colours changed: remap[colour] for each (Palettes.h).
            static void drawBitmap(int16_t x, int16_t y, const uint8_t *image, const uint8_t *remap) { sprite4(image, x, y, remap); }

            static int16_t width(const uint8_t *image)      { return image[0]; }
            static int16_t height(const uint8_t *image)     { return image[1]; }

            static void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c) { gfx_fillRect(x, y, w, h, c); }
            static void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c) { gfx_rect(x, y, w, h, c); }
            static void drawFastHLine(int16_t x, int16_t y, int16_t w, uint8_t c) { gfx_hline(x, y, w, c); }
            static void drawFastVLine(int16_t x, int16_t y, int16_t h, uint8_t c) { gfx_vline(x, y, h, c); }

    };

}

// The game's random numbers, for the Pokitto's random(lo, hi) (an xorshift
// here: newlib's rand() costs flash, and Arduino's random() is taken).
void rndSeed(uint32_t seed);
int32_t rnd(int32_t lo, int32_t hi);        // lo .. hi - 1

using PC = CHGamePlatform::Core;
using PD = CHGamePlatform::Display;
using PB = CHGamePlatform::Buttons;
