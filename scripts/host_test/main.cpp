#include "CHGame.h"
// Plays LeWord on this computer (not the board): first a check of the word
// lists through the game's own SD card code (every word found, non-words
// not, answers only from the 1s, Windows line endings, no card), then an
// autopilot through the splash, the title, games won, lost and given up in
// English and French, the statistics and the music menu, pressing the game's
// own buttons. It saves a frame of each screen and step to shots/*.ppm
// (run.sh), and stops on any undefined behaviour (UBSan), a failed check, or
// a sprite or colour out of place.
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <set>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include "CHGame.h"
#include "SdSpi.h"
#include "Fat.h"
#define private public                     // the harness looks at the game's state
#include "src/LeWord.h"
#undef private

HostChGame chgame;
uint8_t gfx_fb[GFX_FB_STRIDE * GFX_H];
int audio::sfxCount = 0, audio::melodies = 0, audio::lastSfx = -1; bool audio::music_ = false;
int save::stores = 0; uint8_t save::data[save::MAX_DATA]; bool save::have = false;
const uint16_t *pal::current = nullptr;
uint32_t micros() { static uint32_t t = 12345; return t += 25013; }


Game game;
GameCookie cookie;

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { printf("FAILED: " __VA_ARGS__); printf("\n"); failures++; } } while (0)

// --- the framebuffer --------------------------------------------------------------

void gfx_pixel(int x, int y, uint8_t c) {
    if (c > 15) { fprintf(stderr, "bad colour %d\n", c); abort(); }
    if (c == 15) { fprintf(stderr, "drew the clear colour (15) at %d, %d\n", x, y); abort(); }
    if (x < 0 || y < 0 || x >= GFX_W || y >= GFX_H) return;
    uint8_t &b = gfx_fb[y * GFX_FB_STRIDE + x / 2];
    b = (x & 1) ? (b & 0x0F) | (c << 4) : (b & 0xF0) | c;
}
static uint8_t px(int x, int y) { uint8_t b = gfx_fb[y * GFX_FB_STRIDE + x / 2]; return (x & 1) ? b >> 4 : b & 15; }
void remapRect(int x, int y, int w, int h, const uint8_t *remap) {
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++)
        if (i >= 0 && j >= 0 && i < GFX_W && j < GFX_H) gfx_pixel(i, j, remap[px(i, j)]);
}
void gfx_clear(uint8_t c) { memset(gfx_fb, c | (c << 4), sizeof gfx_fb); }
void gfx_hline(int x, int y, int w, uint8_t c) { for (int i = 0; i < w; i++) gfx_pixel(x + i, y, c); }
void gfx_vline(int x, int y, int h, uint8_t c) { for (int i = 0; i < h; i++) gfx_pixel(x, y + i, c); }
void gfx_fillRect(int x, int y, int w, int h, uint8_t c) { for (int j = 0; j < h; j++) gfx_hline(x, y + j, w, c); }
void gfx_rect(int x, int y, int w, int h, uint8_t c) {
    gfx_hline(x, y, w, c); gfx_hline(x, y + h - 1, w, c); gfx_vline(x, y, h, c); gfx_vline(x + w - 1, y, h, c);
}
static uint8_t scratch[1024];
uint8_t *gfx_chunkScratch() { return scratch; }
void sprite4(const uint8_t *spr, int x, int y, const uint8_t *remap, int, uint8_t flip) {
    int w = spr[0], h = spr[1]; const uint8_t *p = spr + 2;
    for (int r = 0; r < h; r++) {
        int runs = *p++, col = 0;
        for (int k = 0; k < runs; k++) {
            uint8_t b = *p++; int len = (b >> 4) + 1, c = b & 15;
            if (c != 15) for (int i = 0; i < len; i++) {
                int xx = (flip & SPR_FLIP_H) ? x + w - 1 - (col + i) : x + col + i;
                gfx_pixel(xx, y + r, remap ? remap[c] : c);
            }
            col += len;
        }
        if (col > w) { fprintf(stderr, "sprite row %d is %d wide, not %d\n", r, col, w); abort(); }
    }
}
int text35(int x, int y, const char *s, uint8_t c) { return 0; }
int text35Width(const char *s) { return 0; }

// --- the SD card --------------------------------------------------------------------
//
// The card holds the files in `card` (name, as 8.3 "ENGLISH TXT": contents), in the
// folder LEWORD. Each file is a run of its own: run.lba is which file.

bool sd::present = true;
static std::vector<std::pair<std::string, std::string>> card;
long fat::reads = 0;
static bool mounted = false;

bool sd::init() { mounted = false; return present; }
int8_t fat::mount(uint8_t *) { if (!sd::present) return E_READ; mounted = true; return OK; }
int8_t fat::folder(const char *name, File &dir, uint8_t *) {
    if (!mounted) return E_NOTFOUND;
    if (std::string(name, 11) != "LEWORD     ") return E_NOTFOUND;
    dir = { 2, 0 }; return OK;
}
int8_t fat::match(const File &, const char *pattern, uint8_t skip, File &f, char *, uint8_t *) {
    if (!mounted) return E_NOTFOUND;
    for (size_t i = 0; i < card.size(); i++)
        if (card[i].first == std::string(pattern, 11)) {
            if (skip--) continue;
            f = { (uint32_t)i + 3, (uint32_t)card[i].second.size() }; return OK;
        }
    return E_NOTFOUND;
}
int8_t fat::runs(const File &f, Run *out, uint8_t maxRuns, uint8_t *) {
    if (!sd::present) return E_READ;
    out[0] = { f.cluster - 3, (f.size + 511) / 512 }; return f.size ? 1 : 0;
}
bool fat::read(const Run *run, uint32_t, uint32_t k, uint8_t *dst) {
    if (!sd::present) return false;
    const std::string &d = card[run[0].lba].second;
    if (k >= run[0].blocks) return false;
    reads++;
    memset(dst, 0xEE, 512);
    memcpy(dst, d.data() + k * 512, std::min<size_t>(512, d.size() - k * 512));
    return true;
}

static std::string slurp(const char *path) {
    std::ifstream f(path, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str();
}

static void loadCard() {
    card = { { "ENGLISH TXT", slurp("../../sdcard/LEWORD/ENGLISH.TXT") }, { "FRENCH  TXT", slurp("../../sdcard/LEWORD/FRENCH.TXT") } };
}

// --- the word lists, through WordList -------------------------------------------

struct List { std::vector<std::string> all; std::set<std::string> words, answers; };

static List parse(const std::string &text) {
    List l; std::stringstream s(text); std::string line;
    while (std::getline(s, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.size() != 6) continue;
        l.all.push_back(line.substr(1)); l.words.insert(line.substr(1));
        if (line[0] == '1') l.answers.insert(line.substr(1));
    }
    return l;
}

static void checkList(GameMode mode, const char *label) {
    const std::string &text = card[mode == GameMode::English ? 0 : 1].second;
    List l = parse(text);
    CHECK(WordList::open(mode), "%s: open", label);
    long before = fat::reads; int most = 0;
    for (auto &w : l.all) {
        long r0 = fat::reads;
        CHECK(WordList::find(w.c_str()) == WordList::Result::Found, "%s: %s not found", label, w.c_str());
        most = std::max(most, (int)(fat::reads - r0));
    }
    // Words that are not: every word with one letter changed, where that is not a word.
    int nots = 0;
    for (size_t i = 0; i < l.all.size(); i += 7) for (int p = 0; p < 5; p++) {
        std::string w = l.all[i]; w[p] = 'A' + (w[p] - 'A' + 1 + p * 5) % 26;
        if (l.words.count(w)) continue;
        nots++;
        CHECK(WordList::find(w.c_str()) == WordList::Result::NotFound, "%s: %s found", label, w.c_str());
    }
    for (const char *w : { "AAAAA", "ZZZZZ", "MMMMM" })
        if (!l.words.count(w)) CHECK(WordList::find(w) == WordList::Result::NotFound, "%s: %s found", label, w);
    std::set<std::string> picked;
    for (int i = 0; i < 2000; i++) {
        char a[6] = {}; CHECK(WordList::pickAnswer(a), "%s: no answer", label);
        CHECK(l.answers.count(a), "%s: picked %s, not an answer", label, a); picked.insert(a);
    }
    printf("  %s: %zu words all found (at most %d block reads each), %d near misses refused, %zu different answers in 2000 picks\n",
           label, l.all.size(), most, nots, picked.size());
    (void)before;
}

static void checkWordLists() {
    printf("Word lists:\n");
    loadCard();
    checkList(GameMode::English, "ENGLISH.TXT");
    checkList(GameMode::French, "FRENCH.TXT");

    // The same lists with \r\n line endings, and the last line with none.
    auto crlf = [](std::string s) { std::string o; for (char c : s) { if (c == '\n') o += '\r'; o += c; } o.resize(o.size() - 2); return o; };
    card[0].second = crlf(card[0].second); card[1].second = crlf(card[1].second);
    checkList(GameMode::English, "ENGLISH.TXT (\\r\\n)");
    checkList(GameMode::French, "FRENCH.TXT (\\r\\n)");

    // A list of three, with one answer.
    card[0].second = "2ABBEY\n1CRANE\n2ZEBRA";
    checkList(GameMode::English, "a list of three");

    // No card; no folder file; not a list.
    loadCard();
    sd::present = false;
    CHECK(!WordList::open(GameMode::English), "opened with no card");
    sd::present = true;
    card[1].first = "FRANCAISTXT";
    CHECK(!WordList::open(GameMode::French), "opened with no FRENCH.TXT");
    card[1] = { "FRENCH  TXT", "<html>not a list</html>\n" };
    CHECK(!WordList::open(GameMode::French), "opened a file that is not a list");
    loadCard();

    // A card pulled after opening: a card error, and the game's message.
    CHECK(WordList::open(GameMode::English), "reopen");
    sd::present = false;
    CHECK(WordList::find("CRANE") == WordList::Result::CardError, "no card error");
    sd::present = true;
}

// --- screenshots ----------------------------------------------------------------------

static std::set<std::string> taken;
static void shot(const std::string &name) {
    if (!taken.insert(name).second) return;
    std::string path = "shots/" + name + ".ppm";
    FILE *f = fopen(path.c_str(), "wb"); fprintf(f, "P6 128 128 255\n");
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) {
        uint16_t c = pal::current[px(x, y)];
        uint8_t rgb[3] = { (uint8_t)((c >> 8 & 15) * 17), (uint8_t)((c >> 4 & 15) * 17), (uint8_t)((c & 15) * 17) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    printf("  frame %6u  %s\n", chgame.frameCount, name.c_str());
}

// --- the autopilot --------------------------------------------------------------------

static void frame(uint8_t buttons = 0) {
    chgame.now = buttons;
    chgame.frameCount++;
    game.loop();
    cookie.flush();
}
static void wait(int n) { while (n--) frame(); }
static void tap(uint8_t b) { frame(b); frame(); }
static void hold(uint8_t b, int n) { while (n--) frame(b); frame(); }

static GamePlayVars &gp() { return game.gamePlayVars; }

static void moveTo(int row, int col) {
    for (int guard = 0; guard < 40; guard++) {
        KeyboardVars &k = gp().keyboard;
        if (k.yCursor < row) tap(DOWN_BUTTON);
        else if (k.yCursor > row) tap(UP_BUTTON);
        else if (k.xCursor < col) tap(RIGHT_BUTTON);
        else if (k.xCursor > col) tap(LEFT_BUTTON);
        else return;
    }
    printf("FAILED: could not reach key %d, %d\n", row, col); failures++;
}

static void typeLetter(char c) {
    for (int r = 0; r < 3; r++) for (int col = 0; col < 10; col++)
        if (Constants::Key_Map[r][col] == c - 'A') { moveTo(r, col); tap(A_BUTTON); return; }
}
static void typeWord(const std::string &w) { for (char c : w) typeLetter(c); }
static void enter() { moveTo(2, 8); tap(A_BUTTON); }
static void del() { moveTo(2, 0); tap(A_BUTTON); }

// A guess for the screenshots: a word of the list, not the answer, sharing as many letters as can be.
static std::string nearWord(const List &l, const std::string &answer, int skip) {
    std::vector<std::pair<int, std::string>> scored;
    for (auto &w : l.all) {
        if (w == answer) continue;
        int s = 0; for (int i = 0; i < 5; i++) s += (w[i] == answer[i]) * 3 + (answer.find(w[i]) != std::string::npos);
        scored.push_back({ -s, w });
    }
    std::sort(scored.begin(), scored.end());
    return scored[std::min<size_t>(skip * 37, scored.size() - 1)].second;
}

static std::string answer() { return std::string(gp().selectedWord, 5); }

static void startGame(bool french) {
    while (game.gameState != GameState::Title) frame();
    while (game.titleScreenVars.index != (french ? TitleScreenMode::French : TitleScreenMode::English))
        tap(french ? RIGHT_BUTTON : LEFT_BUTTON);
    tap(A_BUTTON);
    for (int i = 0; i < 5 && game.gameState != GameState::Game_Play; i++) frame();
    CHECK(game.gameState == GameState::Game_Play, "no game began");
}

static void toTitle() {
    for (int i = 0; i < 400 && game.gameState != GameState::Title; i++) {
        if (game.gameState == GameState::Stats && i % 10 == 0) tap(A_BUTTON); else frame();
    }
}

int main(int argc, char **argv) {

    checkWordLists();
    loadCard();
    List english = parse(card[0].second), french = parse(card[1].second);

    printf("Autopilot:\n");
    pal::init(Palettes::Splash);
    cookie.load();
    game.setup(&cookie);

    // The splash, the title.
    wait(30); shot("01_Splash");
    wait(20); tap(A_BUTTON);
    wait(60); shot("02_Title");
    for (int i = 0; i < 400 && game.titleScreenVars.frameIndex != 9; i++) frame();
    shot("02_Title_Letter_Turning");

    // No card: the title says so.
    sd::present = false;
    tap(A_BUTTON); wait(4);
    CHECK(game.gameState == GameState::Title && game.titleScreenVars.noWords > 0, "no card: no message");
    shot("03_Title_No_Card");
    sd::present = true;
    wait(Constants::NoWords_Frames);

    // The sound setting.
    while (game.titleScreenVars.index != TitleScreenMode::SoundEffects) tap(RIGHT_BUTTON);
    shot("04_Title_Sound");
    SoundSettings before = cookie.sfx;
    tap(DOWN_BUTTON); CHECK(cookie.sfx != before, "sound setting unchanged");
    tap(UP_BUTTON); CHECK(cookie.sfx == before, "sound setting not back");

    // An English game: a word, a near miss, a non-word, QWERT, and the answer.
    startGame(false);
    std::string ans = answer();
    CHECK(english.answers.count(ans), "answer %s is not a 1 of the list", ans.c_str());
    wait(2); shot("10_Game_Start");
    std::string g1 = nearWord(english, ans, 3), g2 = nearWord(english, ans, 0);
    typeWord(g1.substr(0, 3)); wait(3); shot("11_Typing");
    typeWord(g1.substr(3)); enter(); wait(2); shot("12_First_Guess");
    CHECK(gp().guesses.yCursor == 1, "a real word was not taken");
    typeWord("ZQXJV"); enter(); wait(4); shot("13_Not_In_List");
    CHECK(gp().checkState == CheckState::InvalidWord, "ZQXJV taken");
    tap(A_BUTTON); for (int i = 0; i < 5; i++) tap(B_BUTTON);
    typeWord("QWERT"); enter(); wait(4); shot("14_Hanski");
    tap(A_BUTTON); for (int i = 0; i < 5; i++) del();
    typeWord(g2); enter(); wait(2); shot("15_Second_Guess");
    typeWord(ans); enter(); wait(8); shot("16_Correct");
    CHECK(gp().checkState == CheckState::CorrectWord, "answer not correct");
    wait(40); tap(A_BUTTON); wait(2);
    CHECK(game.gameState == GameState::Stats, "no statistics");
    CHECK(cookie.gamesWon_EN == 1 && cookie.distribution_EN[2] == 1, "win not counted");
    shot("17_Statistics_1"); tap(A_BUTTON); wait(2); shot("18_Statistics_2");
    tap(A_BUTTON);

    // An English game lost: six real words, none the answer.
    startGame(false);
    ans = answer();
    for (int i = 0; i < 6; i++) { typeWord(nearWord(english, ans, i * 3 + 1)); enter(); }
    wait(4); shot("20_Too_Many_Guesses");
    CHECK(gp().checkState == CheckState::TooManyAttempts, "not lost after six");
    tap(A_BUTTON); wait(2); shot("21_Statistics_Lost_2");
    CHECK(cookie.gamesPlayed_EN == 2 && cookie.currentStreak_EN == 0, "loss not counted");
    toTitle();

    // A French game: a guess, the music menu, then given up (held B).
    startGame(true);
    ans = answer();
    CHECK(french.answers.count(ans), "French answer %s not in list", ans.c_str());
    typeWord(nearWord(french, ans, 0)); enter(); typeWord(nearWord(french, ans, 2)); enter();
    typeWord("XQZ"); wait(2); shot("30_French_Game");
    tap(START_BUTTON); wait(3);
    CHECK(game.gameState == GameState::Pause, "no pause");
    shot("31_Music_Menu");
    frame(RIGHT_BUTTON); wait(12); shot("32_Music_Menu_Turning"); wait(20);
    CHECK(gp().cursor == 1, "the cassettes did not turn");
    shot("33_Music_Menu_Track_2");
    tap(A_BUTTON); wait(3);
    CHECK(game.gameState == GameState::Game_Play && cookie.track == 1, "track not kept");
    CHECK(gp().guesses.chars[2][2] == 'Z', "the game was not kept");
    hold(B_BUTTON, Constants::Hold_To_Quit + 2); wait(2); shot("34_Given_Up");
    CHECK(gp().checkState == CheckState::Quit, "not given up");
    tap(A_BUTTON); toTitle();

    // The card pulled out in a game: the guess shakes and the message shows.
    startGame(false);
    ans = answer();
    typeWord(nearWord(english, ans, 5));
    sd::present = false; enter(); wait(4); shot("35_Card_Pulled");
    CHECK(gp().checkState == CheckState::NoWords, "no card message in game");
    sd::present = true; tap(A_BUTTON); enter(); wait(2);
    CHECK(gp().guesses.yCursor == 1, "the card put back was not read");

    // Clearing the statistics: hold B on them.
    hold(B_BUTTON, Constants::Hold_To_Quit + 2); tap(A_BUTTON); wait(2);
    hold(B_BUTTON, Constants::Hold_To_Quit + 2);
    CHECK(cookie.gamesPlayed_EN == 0 && cookie.gamesWon_EN == 0, "statistics not cleared");
    CHECK(cookie.gamesPlayed_FR == 1, "French statistics cleared too");

    // The statistics from the title, with big numbers.
    toTitle();
    cookie.gamesPlayed_FR = 1234; cookie.gamesWon_FR = 999; cookie.currentStreak_FR = 7; cookie.maxStreak_FR = 88;
    for (int i = 0; i < 6; i++) cookie.distribution_FR[i] = (uint16_t[]){ 3, 40, 310, 401, 200, 45 }[i];
    cookie.saveCookie();
    while (game.titleScreenVars.index != TitleScreenMode::FrenchStats) tap(RIGHT_BUTTON);
    shot("05_Title_French_Stats");
    tap(A_BUTTON); wait(2); shot("40_French_Statistics_1"); tap(A_BUTTON); wait(2); shot("41_French_Statistics_2");

    // The save survives a restart.
    GameCookie again; again.load();
    CHECK(again.track == 1 && again.gamesPlayed_FR == 1234, "save not kept");

    printf("frame %u: %d effects, %d melodies, %d saves; %ld card reads\n",
           chgame.frameCount, audio::sfxCount, audio::melodies, save::stores, fat::reads);
    if (failures) { printf("%d FAILED\n", failures); return 1; }
    printf("all passed\n");
    return 0;
}
