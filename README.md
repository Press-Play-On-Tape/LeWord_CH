# LeWord for CHGame

Guess the five-letter word in six tries, in English or in French. After each guess its letters turn green (in the word, in that place) or orange (in the word, somewhere else), and the keyboard shows which letters are left.

This is Press Play On Tape's Pokitto game, ported to CHGame. The Pokitto project is kept unchanged in [original/](original/).

## The SD card

The words are on the SD card, as they were on the Pokitto. Copy the folder [sdcard/LEWORD](sdcard/LEWORD) to the top level of a FAT32 or FAT16 microSD card (not exFAT, which cards of 64 GB and more come as):

```
LEWORD/ENGLISH.TXT     2,577 words, 2,429 of which the game may choose
LEWORD/FRENCH.TXT      5,030 words
```

Without them, choosing a language says so on the title, and the game stays there. If the card is taken out mid-game, the guess shakes and the message shows. Put the card back and enter the guess again.

### Editing the words

The lists are plain text, one word to a line, so you can open them in any text editor:

```
1ABOUT      1: the game may choose it, and you may guess it
2ABAFT      2: you may guess it, but the game never chooses it
```

A line that is just the word (`ABOUT`) counts as 1. After editing, run:

```
python3 scripts/make_words.py
```

It sorts the lists (the game finds a guess by halving the list, so the order matters), changes lower case to capitals and removes repeated words. It stops at any line that is not five letters A to Z, so write French words without accents (`ETAIT`). `python3 scripts/make_words.py --original` makes both lists again from the Pokitto's files.

The game finds a guess in at most 14 reads of the card, and it needs no index in flash. If a list's lines end in `\r\n` (Windows), the game reads those too.

## Controls

| Button | Title | Playing |
|---|---|---|
| D-pad | LEFT / RIGHT: English, French, their statistics, sound. UP / DOWN: to the statistics; on the sound setting: music, effects, both or none | Move over the keyboard |
| A | Choose | Type the letter. On ⇤ delete, on ↵ enter the guess |
| B | | Delete a letter. Hold to give up the word |
| START / SELECT | | The music menu |

On the statistics, A turns the page and hold B clears that language's statistics. On the music menu, LEFT and RIGHT turn the cassettes and play each. A keeps the one at the front as the title's music, a tap of START goes back to the game, and holding START goes to the title. Holding START for 3 s goes back to the CHGame menu, from anywhere.

## Screen layout

The Pokitto's screen was 110 × 88 and CHGame's is 128 × 128, so nothing is shrunk:

- **The title, the statistics and the music menu** are drawn as they were, moved to the middle. The big letters drift across the whole screen.
- **The play screen** is laid out again to use the extra room. All six rows of guesses and the keyboard fit at once, so it no longer scrolls, and UP no longer hides the keyboard. The squares are 12 pixels (the Pokitto's were 10). After a guess, the messages ("Not in list", "The word was:" and the word) show where the keyboard was.

The places are in [src/utils/Constants.h](src/utils/Constants.h), under `Layout`.

## Art

Every image is a PNG in [art/](art/), at the size it is drawn. Edit them with any paint program, then rebuild the image data:

```
python3 scripts/make_art.py
```

This writes [src/images/Sprites.h](src/images/Sprites.h) and [Sprites.cpp](src/images/Sprites.cpp), plus `art/sheet.png` (every sprite at 4×) so you can check the result.

- **Transparency:** magenta (#FF00FF) is see-through. Fully transparent pixels work too.
- **Colours:** the screen shows 16 colours at a time, one of which is "clear", so each kind of screen has a palette, and the PNGs are indexed in it. Any other colour becomes the nearest one in the palette.
  - `art/palette/LeWord.clr`: everything else. These are the Pokitto "duel" palette's colours that LeWord used; its cream is white here, to make room.
  - `LeWord_Tapes.clr`: the `Tape_*` cassettes. The same palette, with red, dark red and yellow in place of three colours that the music menu doesn't use.
  - `LeWord_Splash.clr`: the `Splash_*` pictures.

  On a Mac, open a `.clr` from the colour picker (Colour Palettes tab, menu > Open...), or copy it to `~/Library/Colors`. The `.ase` files hold the same colours for Photoshop, Aseprite, Affinity and Pixelmator. To change a colour, change it in both `scripts/make_art.py` and [src/utils/Palettes.h](src/utils/Palettes.h), then run `python3 scripts/make_swatches.py`.
- **Sets:** the images the game picks by number, such as `Images::Letters[]` (the drifting letters) and `Images::Tile_Letters[]`, are listed in [src/images/Images.cpp](src/images/Images.cpp).
- **Drawn with the font on the Pokitto, PNGs here:** `Letter_A`–`Letter_Z` are the letters on the squares, and `Digit_0`–`Digit_9` the statistics' figures (6 × 7, new). `NoWords_EN` and `NoWords_FR` are the "no word list" messages.
- **Splash screen:** the `Splash_*` images and the splash's animation are Regicide's ([../Regicide_CH](../Regicide_CH)).

`scripts/convert_pokitto_art.py` made the first PNGs from the Pokitto originals' data, colour for colour. It never overwrites a PNG already in `art/` unless you name it or pass `--force`, so your edits are safe.

## Sound

CHGame has one buzzer and plays one note at a time. The Pokitto streamed three recorded tracks from its SD card (the three cassettes) and played sampled effects, so here:

- the three tracks are new melodies written for the buzzer: track 1 (green) in C major, track 2 (red) in A minor, track 3 (blue) a march in G;
- the four dings (one to four letters found) and the fanfare for a word guessed are short step tables, at the pitches of the samples they replace.

They are in [src/sounds/Sounds.h](src/sounds/Sounds.h). As before, music plays on the title and the effects during a game.

## Changes from the Pokitto version

- **The music menu** changed track without a sound: the music had been faded out for the game. Now you hear each track as you turn to it, and the music stops when you go back to the game.
- **Too many guesses:** the statistics' bar chart highlighted the row of whichever game had been played before. A lost game now highlights none, as a word given up already did.
- **Clearing the statistics** (hold B): the English statistics were cleared but not saved, and the French were saved just before they were cleared. Either way, they came back after switching off unless something else was saved first. Both are saved now.
- **The French statistics' header** read STATISITIQUES. It now reads STATISTIQUES (in `art/Statistics_Header_FR.png`).
- **The drifting letters:** 4 of the 36 (the small C in one colour and all three small Ds) never appeared. Now all of them do.
- **"Correct!"** in French was drawn over the guesses. It now shows in the same place as the English.
- **A new save** starts on track 1. The Pokitto's cookie left the track unset.

## Building

Open `LeWord_CH.ino` in the Arduino IDE with the CHGame board package, then choose board Rev0 or Rev1. Or, without the IDE:

```
sh scripts/build.sh            # both boards; or rev0 / rev1
```

This uses the board package's own compiler and settings, including the CHSd library for the SD card. It writes `build/rev0/LeWord_CH.bin` and `build/rev1/LeWord_CH.bin`. A build uses about 43.3 KB of the 50.9 KB of flash (21.6 KB of that is art), and 12.2 KB of the 18.4 KB of RAM.

To pack both into `build/LeWord_CH.chgame` for the SD card menu:

```
python3 scripts/make_chgame.py
```

The package carries the game but not its words: copy the `LEWORD` folder to the card as well. The menu picture is [docs/cart.png](docs/cart.png). It is the title screen, made by `python3 scripts/make_cart.py` from the host test's frames. The Pokitto original had no LICENSE file. If you add one at the top of the sketch, `make_chgame.py` includes it in the package.

## Testing on a computer

```
sh scripts/host_test/run.sh
```

This runs the game on a Mac with stand-ins for the CHGame libraries. The stand-in SD card serves `sdcard/LEWORD` in 512-byte blocks, as the card does. It runs in two parts:

1. **Word-list checks**, through the game's own code:
   - every word of both lists is found;
   - near misses and non-words are not;
   - 2,000 answers are chosen, all of them `1`s;
   - the same with `\r\n` line endings;
   - no card, no file, and a file that is not a list;
   - a card pulled out after opening.
2. **An autopilot** goes through:
   - the splash and the title, with and without a card;
   - an English game won (with "Not in list" and QWERT on the way), and one lost;
   - a French game with the music menu, then given up;
   - a card pulled out mid-guess;
   - clearing the statistics, and the save surviving a restart.

It saves a frame of each screen to `scripts/host_test/shots/`, and stops on any undefined behaviour or failed check.

The SD card code has not yet run on a board. The first session on a real CHGame should check a FAT32 card, a FAT16 card, and pulling the card out mid-game.
