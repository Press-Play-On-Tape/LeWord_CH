#pragma once

#include <stdint.h>

// -----------------------------------------------------------------------------
//  The screen shows 16 colours at a time, so each kind of screen has its
//  palette, loaded as the game goes to it (Game::setPalette). They are the
//  same colours as PAL, TAPE_PAL and SPLASH_PAL in scripts/make_art.py, which
//  the art/*.png are drawn in, and art/palette/*.clr: change them together.
// -----------------------------------------------------------------------------

namespace Palettes {

    // The colours of the Pokitto's "duel" palette that LeWord drew with, in
    // RGB444. Its cream is white here, for room.
    static const uint16_t Game[16] = {
        0x000,      //  0 black
        0x444,      //  1 dark grey
        0x655,      //  2 grey
        0xAAB,      //  3 light grey: the keys
        0xEFF,      //  4 white
        0xFA0,      //  5 orange: a letter in the wrong place
        0x582,      //  6 green: a letter in the right place
        0x4AD,      //  7 blue
        0x066,      //  8 teal
        0x234,      //  9 navy           } the letters drifting behind,
        0x346,      // 10 navy, light    } each in two shades
        0x021,      // 11 forest         }
        0x032,      // 12 forest, light  }
        0x312,      // 13 plum           }
        0x424,      // 14 plum, light    }
        0xF0F,      // 15 clear: never drawn
    };

    // The music menu: Game with 1, 3 and 6 changed for the cassettes' red,
    // dark red and yellow. That screen draws no keys, squares or greys.
    static const uint16_t Tapes[16] = {
        0x000, 0xD46, 0x655, 0x612, 0xEFF, 0xFA0, 0xFE3, 0x4AD,
        0x066, 0x234, 0x346, 0x021, 0x032, 0x312, 0x424, 0xF0F,
    };

    // The splash screen's own colours (Regicide's: Scrambler's, from Dark Trails).
    static const uint16_t Splash[16] = {
        0x000,      //  0 black
        0xFFF,      //  1 white
        0x00F,      //  2 blue
        0x29F,      //  3 light blue
        0xF04,      //  4 red
        0xF91,      //  5 orange
        0xFF1,      //  6 yellow
        0x174,      //  7 dark green
        0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000,
        0xF0F,      // 15 clear: never drawn
    };

    namespace SplashColour {
        constexpr uint8_t White = 1;
    }

}

// The game's colours by name (Palettes::Game).
namespace Colour {
    constexpr uint8_t Black = 0;
    constexpr uint8_t DarkGrey = 1;
    constexpr uint8_t Grey = 2;
    constexpr uint8_t LightGrey = 3;
    constexpr uint8_t White = 4;
    constexpr uint8_t Orange = 5;
    constexpr uint8_t Green = 6;
    constexpr uint8_t Blue = 7;
    constexpr uint8_t Teal = 8;
}
