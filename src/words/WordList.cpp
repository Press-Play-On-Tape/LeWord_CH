#include "WordList.h"

#include <string.h>
#include <CHGfx.h>
#include <SdSpi.h>
#include <Fat.h>
#include "../platform/CHGamePlatform.h"

namespace WordList {

    static const uint8_t MaxRuns = 6;           // a file in more pieces than this is not used: copy it again
    static fat::Run runs[MaxRuns];
    static uint8_t nRuns = 0;                   // 0: not open
    static uint8_t recordLength;                // 7 (lines end \n) or 8 (\r\n)
    static uint32_t count;                      // words in the list
    static int32_t cached;                      // which block of the file is in the chunk scratch


    // Block k of the file, in the chunk scratch (which the screen's flush
    // reuses, so a call starts with cached = -1); nullptr if the card failed.
    static const uint8_t *block(uint32_t k) {

        uint8_t *buffer = gfx_chunkScratch();

        if ((int32_t)k != cached) {

            if (!fat::read(runs, nRuns, k, buffer)) {
                cached = -1;
                nRuns = 0;
                return nullptr;
            }

            cached = (int32_t)k;

        }

        return buffer;

    }


    // Word i's line: its mark and five letters. A line may cross from one
    // block to the next.
    static bool record(uint32_t i, char *out) {

        uint32_t at = i * recordLength;

        for (uint8_t j = 0; j < 6; j++, at++) {

            const uint8_t *b = block(at >> 9);
            if (!b) return false;
            out[j] = (char)b[at & 511];

        }

        return true;

    }


    bool open(GameMode mode) {

        nRuns = 0;
        cached = -1;

        uint8_t *buffer = gfx_chunkScratch();
        fat::File folder, file;

        if (!sd::init()) return false;
        if (fat::mount(buffer) != fat::OK) return false;
        if (fat::folder("LEWORD     ", folder, buffer) != fat::OK) return false;
        if (fat::match(folder, mode == GameMode::English ? "ENGLISH TXT" : "FRENCH  TXT", 0, file, nullptr, buffer) != fat::OK) return false;

        int8_t n = fat::runs(file, runs, MaxRuns, buffer);
        if (n <= 0 || file.size < 6) return false;
        nRuns = (uint8_t)n;


        // How its lines end: \n (7 bytes a line) or \r\n (8). The last line
        // may have no ending.

        const uint8_t *b = block(0);
        if (!b) return false;

        if (file.size == 6 || b[6] == '\n') {
            recordLength = 7;
        }
        else if (b[6] == '\r') {
            recordLength = 8;
        }
        else {
            nRuns = 0;
            return false;
        }

        count = (file.size + recordLength - 6) / recordLength;


        // A first look at the first word, to catch a file of something else.

        char first[6];
        if (!record(0, first) || (first[0] != '1' && first[0] != '2') || first[1] < 'A' || first[1] > 'Z') {
            nRuns = 0;
            return false;
        }

        return true;

    }


    bool isOpen() {

        return nRuns > 0;

    }


    bool pickAnswer(char *word) {

        cached = -1;
        if (nRuns == 0) return false;

        char r[6];

        for (uint8_t tries = 0; tries < 100; tries++) {

            if (!record((uint32_t)rnd(0, (int32_t)count), r)) return false;

            if (r[0] == '1') {
                memcpy(word, r + 1, 5);
                return true;
            }

        }

        // A list with few answers: the first one there is.

        for (uint32_t i = 0; i < count; i++) {

            if (!record(i, r)) return false;

            if (r[0] == '1') {
                memcpy(word, r + 1, 5);
                return true;
            }

        }

        return false;

    }


    Result find(const char *word) {

        cached = -1;
        if (nRuns == 0) return Result::CardError;

        uint32_t lo = 0, hi = count;
        char r[6];

        while (lo < hi) {

            uint32_t mid = (lo + hi) / 2;

            if (!record(mid, r)) return Result::CardError;

            int c = memcmp(r + 1, word, 5);

            if (c == 0) return Result::Found;
            if (c < 0) {
                lo = mid + 1;
            }
            else {
                hi = mid;
            }

        }

        return Result::NotFound;

    }

}
