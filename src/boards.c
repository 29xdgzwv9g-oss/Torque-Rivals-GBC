/* Arcade leaderboards: season scores, lap records and initials. */
#pragma bank 255

#include <string.h>
#include "common.h"
#include "gfx.h"
#include "music.h"
#include "track.h"
#include "story.h"
#include "boards.h"

#define SLOT ((uint8_t *)0xB000)
#define BOARDS_VERSION 1
#define NO_RANK 0xFF

static Boards boards;
static uint8_t ranks[NUM_BOARDS];       /* this season's rows, or NO_RANK */
static uint16_t tally[NUM_BOARDS];

/* The people to beat until real ones do. data/balance.json sets them. */
static const Score house_scores[NUM_BOARDS][BOARD_ROWS] = BOARDS_INIT;
static const Lap house_laps[NUM_LAPS] = LAPS_INIT;

static const char * const titles[NUM_BOARDS] = {
    "FASTEST SEASON", "MOST DARES WON", "MOST DAMAGE", "MOST CRED"
};
static const char * const rules[NUM_BOARDS] = {
    "BEAT ZERO TO GET ON", "TIES: FASTEST WINS", "DEALT IN ONE SEASON", "EARNED IN ONE SEASON"
};
static const char * const places[BOARD_ROWS] = { "1ST", "2ND", "3RD", "4TH", "5TH" };

/* ---------------------------------------------------------------- storage */
static uint8_t checksum(void) {
    const uint8_t *p = (const uint8_t *)&boards;
    uint8_t s = 0xA5, n = (uint8_t)(sizeof(Boards) - 1);
    while (n--) s = (uint8_t)((s << 1) | (s >> 7)) ^ *p++;
    return s;
}

static void store(void) {
    boards.checksum = checksum();
    ENABLE_RAM;
    SWITCH_RAM(0);
    memcpy(SLOT, &boards, sizeof(Boards));
    DISABLE_RAM;
}

void boards_reset(void) BANKED {
    boards.magic[0] = 'L'; boards.magic[1] = 'B';
    boards.version = BOARDS_VERSION;
    memcpy(boards.last, "AAA", 3);
    memcpy(boards.score, house_scores, sizeof(house_scores));
    memcpy(boards.lap, house_laps, sizeof(house_laps));
    store();
}

void boards_load(void) BANKED {
    ENABLE_RAM;
    SWITCH_RAM(0);
    memcpy(&boards, SLOT, sizeof(Boards));
    DISABLE_RAM;
    if (boards.magic[0] != 'L' || boards.magic[1] != 'B' || boards.version != BOARDS_VERSION ||
        boards.checksum != checksum()) boards_reset();
}

/* ---------------------------------------------------------------- ranking */
static uint8_t better(uint8_t board, uint16_t value, uint16_t time, const Score *s) {
    if (board != BOARD_TIME && value != s->value) return value > s->value;
    return time < s->time;
}

/* Returns the row it took, or NO_RANK. Whoever set a score first keeps it. */
static uint8_t insert(uint8_t board, uint16_t value, uint16_t time) {
    Score *s = boards.score[board];
    uint8_t row = 0, i;
    while (row < BOARD_ROWS && !better(board, value, time, &s[row])) row++;
    if (row == BOARD_ROWS) return NO_RANK;
    for (i = BOARD_ROWS - 1; i > row; i--) memcpy(&s[i], &s[i - 1], sizeof(Score));
    s += row;
    memcpy(s->name, run.name[0] ? run.name : "VAN", 3);
    s->value = value;
    s->time = time;
    return row;
}

static uint8_t lap_index(uint8_t track) {
    return TRACK_ID(track) + (track & TRACK_REVERSE ? NUM_TRACKS : 0);
}

static uint8_t set_lap(uint8_t i, uint16_t frames) {
    Lap *l = &boards.lap[i];
    if (!frames || frames >= l->frames) return 0;
    memcpy(l->name, run.name[0] ? run.name : "VAN", 3);
    l->frames = frames;
    return 1;
}

uint8_t lap_submit(uint8_t track, uint16_t frames) BANKED {
    if (!set_lap(lap_index(track), frames)) return 0;
    store();
    return 1;
}

/* Runs before a season is loaded, so these go in under Vance's own name. */
void boards_import(const uint8_t *laps, uint8_t count, uint16_t cred) BANKED {
    uint8_t i;
    for (i = 0; i < count; i++, laps += 2) set_lap(i, laps[0] | ((uint16_t)laps[1] << 8));
    if (cred) insert(BOARD_CRED, cred, 0xFFFF);
    store();
}

/* The season is already over in the save when this runs, so a power cut can
   never enter it twice. New Game + brings a finished car, and a season from
   an older version was not counted from the start: neither one ranks. */
void season_submit(uint8_t won) BANKED {
    uint8_t i;
    uint32_t t = run.time / 6;
    uint16_t time = t > 0xFFFF ? 0xFFFF : (uint16_t)t;
    tally[BOARD_TIME] = time;
    tally[BOARD_DARES] = run.dares;
    tally[BOARD_DAMAGE] = run.damage;
    tally[BOARD_CRED] = run.score;
    for (i = 0; i < NUM_BOARDS; i++)
        ranks[i] = run.unranked || (i == BOARD_TIME ? !won : !tally[i]) ? NO_RANK : insert(i, tally[i], time);
    store();
}

/* ---------------------------------------------------------------- text */
/* "21.4" */
static uint8_t secs_text(uint16_t tenths, char *out) {
    uint8_t n = num_to_str(out, tenths / 10);
    out[n++] = '.';
    out[n++] = '0' + tenths % 10;
    out[n] = 0;
    return n;
}

/* "19:05.4" */
static uint8_t clock_text(uint16_t tenths, char *out) {
    uint8_t n = num_to_str(out, tenths / 600);
    uint16_t rest = tenths % 600;
    out[n++] = ':';
    if (rest < 100) out[n++] = '0';
    return n + secs_text(rest, out + n);
}

/* Right-aligned, ending in column 18. */
static void print_value(uint8_t y, uint8_t board, uint16_t value) {
    char s[10];
    uint8_t n = board == BOARD_TIME ? clock_text(value, s) : num_to_str(s, value);
    print(19 - n, y, s);
}

static void print_name(uint8_t x, uint8_t y, const char *name) {
    char s[4];
    memcpy(s, name, 3);
    s[3] = 0;
    print(x, y, s);
}

void lap_text(uint8_t track, char *out) BANKED {
    const Lap *l = &boards.lap[lap_index(track)];
    str_copy(out, "LAP RECORD ");
    memcpy(out + 11, l->name, 3);
    out[14] = ' ';
    secs_text(l->frames / 6, out + 15);
}

/* ---------------------------------------------------------------- initials */
static const char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.!-";
#define NUM_LETTERS (sizeof(letters) - 1)

static uint8_t letter_index(char c) {
    uint8_t i;
    for (i = 0; i < NUM_LETTERS; i++) if (letters[i] == c) return i;
    return 0;
}

static void draw_letters(const char *name, uint8_t at) {
    uint8_t i, x;
    for (i = 0; i < 3; i++) {
        x = 7 + i * 3;
        put_tile(x, 10, name[i] - 32);
        attr_rect(x, 10, 1, 1, i == at ? 2 : PAL_UI);
        put_tile(x, 12, i == at ? UI_HEDGE : 0);
        attr_rect(x, 12, 1, 1, 2);
    }
}

/* Starts from the name you used last this season, or the last one on the
   cartridge. Hold up or down to spin. */
static void ask_initials(void) {
    char name[3];
    uint8_t at = 0, held = 0, i, dir;
    memcpy(name, run.name[0] ? run.name : boards.last, 3);
    print(3, 7, "YOUR INITIALS?");
    attr_rect(3, 7, 14, 1, 3);
    print(1, 14, "UP/DOWN: LETTER");
    attr_rect(1, 14, 18, 1, 6);
    print(0, 17, "B:BACK        A:NEXT");
    attr_rect(14, 17, 6, 1, 2);
    for (i = 0; i < 3; i++) draw_box(6 + i * 3, 9, 3, 3);
    draw_letters(name, at);
    screen_on();
    while (at < 3) {
        frame();
        dir = joy & (J_UP | J_DOWN);
        if (!dir) held = 0;
        else if (++held == 1 || held == 20) {
            if (held == 20) held = 16;
            i = letter_index(name[at]);
            if (dir & J_UP) i = i + 1 < NUM_LETTERS ? i + 1 : 0;
            else i = i ? i - 1 : NUM_LETTERS - 1;
            name[at] = letters[i];
            draw_letters(name, at);
            sfx(SFX_MOVE);
        }
        if (joy_pressed & J_START) break;
        if (joy_pressed & (J_A | J_RIGHT)) {
            if (at == 2 && !(joy_pressed & J_A)) continue;
            at++;
            sfx(SFX_MOVE);
            draw_letters(name, at);
        } else if ((joy_pressed & (J_B | J_LEFT)) && at) {
            at--;
            sfx(SFX_MOVE);
            draw_letters(name, at);
        }
    }
    sfx(SFX_HEART);
    memcpy(run.name, name, 3);
    memcpy(boards.last, name, 3);
}

/* ---------------------------------------------------------------- screens */
static void draw_board(uint8_t b, uint8_t mine) {
    uint8_t i, y;
    const Score *s = boards.score[b];
    title_page(titles[b]);
    print((20 - strlen(rules[b])) >> 1, 2, rules[b]);
    attr_rect(0, 2, 20, 1, 6);
    for (i = 0; i < BOARD_ROWS; i++, s++) {
        y = 4 + i * 2;
        print(1, y, places[i]);
        print_name(5, y, s->name);
        if (b == BOARD_DARES) {
            print_num(9, y, s->value, 2);
            attr_rect(11, y, 8, 1, 6);
            print_value(y, BOARD_TIME, s->time);
        } else print_value(y, b, b == BOARD_TIME ? s->time : s->value);
        attr_rect(1, y, b == BOARD_DARES ? 10 : 19, 1, i == mine ? 2 : i ? PAL_UI : 4);
        if (i == mine) put_tile(0, y, UI_CURSOR);
    }
}

static void draw_laps(uint8_t reversed, uint8_t mine) {
    uint8_t i, n;
    const Lap *l = &boards.lap[reversed ? NUM_TRACKS : 0];
    title_page(reversed ? "LAPS, REVERSED" : "FASTEST LAPS");
    for (i = 0; i < NUM_TRACKS; i++, l++) {
        track_name(i, strbuf);
        /* Long names lose their last word: "CONTAINER MAZE". */
        n = strlen(strbuf);
        if (n > 11) {
            while (strbuf[n] != ' ') n--;
            strbuf[n] = 0;
        }
        print(0, 3 + i, strbuf);
        print_name(12, 3 + i, l->name);
        if (i == mine) attr_rect(0, 3 + i, 20, 1, 2);
        else if (mine == NO_RANK) attr_rect(12, 3 + i, 3, 1, 2);
        print(20 - secs_text(l->frames / 6, strbuf), 3 + i, strbuf);
    }
    if (mine != NO_RANK) return;
    print(1, 14, "ANY CAR, ANY SEASON");
    attr_rect(1, 14, 19, 1, 6);
}

static void draw_career(void) {
    uint8_t i;
    title_page("YOUR CAREER");
    print(1, 3, "SEASONS");
    print_num(16, 3, save.runs_played, 3);
    print(1, 4, "CHAMPIONSHIPS");
    print_num(16, 4, save.runs_won, 3);
    print(1, 7, "ENDINGS");
    attr_rect(1, 7, 18, 1, 3);
    for (i = 0; i < NUM_ENDINGS; i++) {
        uint8_t seen = save.endings & (1 << i);
        ending_name(i, strbuf);
        print(3, 9 + i, seen ? strbuf : "???");
        put_tile(1, 9 + i, seen ? UI_HEART : UI_HEART_EMPTY);
        attr_rect(1, 9 + i, 18, 1, seen ? 5 : 6);
    }
}

#define PAGE_LAPS   NUM_BOARDS
#define PAGE_CAREER (NUM_BOARDS + 2)
#define NUM_PAGES   (NUM_BOARDS + 3)

/* From the menu you page through it. Left alone, the title screen shows it
   like an arcade cabinet does, and any button goes back. */
void boards_screen(uint8_t attract) BANKED {
    uint8_t page = 0, t;
    music_play(SONG_TITLE);
    for (;;) {
        if (page < PAGE_LAPS) draw_board(page, NO_RANK);
        else if (page < PAGE_CAREER) draw_laps(page - PAGE_LAPS, NO_RANK);
        else draw_career();
        if (attract) {
            print(4, 17, "PRESS A BUTTON");
            attr_rect(4, 17, 14, 1, 2);
            screen_on();
            for (t = 0; t < 240; t++) {
                frame();
                if (joy_pressed) return;
            }
            if (++page == PAGE_LAPS + 1) return;
            continue;
        }
        print(0, 17, "B:BACK     <      >");
        print_num(13, 17, page + 1, 1);
        print(14, 17, "/");
        print_num(15, 17, NUM_PAGES, 1);
        attr_rect(11, 17, 8, 1, 2);
        screen_on();
        do { frame(); } while (!(joy_pressed & (J_LEFT | J_RIGHT | J_UP | J_DOWN | J_A | J_B | J_START)));
        if (joy_pressed & J_B) { sfx(SFX_MOVE); return; }
        if (joy_pressed & (J_LEFT | J_UP)) page = page ? page - 1 : NUM_PAGES - 1;
        else page = page + 1 < NUM_PAGES ? page + 1 : 0;
        sfx(SFX_MOVE);
    }
}

static void wait_next(void) {
    print(14, 17, "A:NEXT");
    attr_rect(14, 17, 6, 1, 2);
    screen_on();
    while (!(wait_button() & (J_A | J_START)));
    sfx(SFX_OK);
}

/* Every new record: the board with your row lit, and the name to put on it.
   The first one of a season asks for the letters. After that they are filled
   in and A confirms. `page` is a season board, or PAGE_LAPS and up. */
static void sign(uint8_t page, uint8_t row, char *name) {
    uint8_t ask = !run.name[0], button;
    if (!ask) {
        memcpy(name, run.name, 3);      /* it may have changed since */
        store();
    }
    for (;;) {
        if (ask) {
            title_page(page < PAGE_LAPS ? titles[page] : "LAP RECORD!");
            if (page < PAGE_LAPS) {
                print(5, 3, places[row]);
                print(9, 3, "PLACE!");
            } else {
                track_name(row, strbuf);
                print((20 - strlen(strbuf)) >> 1, 3, strbuf);
                if (page > PAGE_LAPS) print(6, 4, "REVERSED");
            }
            attr_rect(0, 3, 20, 2, 2);
            ask_initials();
            memcpy(name, run.name, 3);
            store();
        }
        if (page < PAGE_LAPS) draw_board(page, row);
        else draw_laps(page - PAGE_LAPS, row);
        if (ask) { wait_next(); return; }
        print(4, 15, "SIGN AS");
        print_name(12, 15, name);
        print(15, 15, "?");
        attr_rect(4, 15, 12, 1, 3);
        print(0, 17, "B:CHANGE   A:CONFIRM");
        attr_rect(11, 17, 9, 1, 2);
        screen_on();
        button = wait_button();
        if (!(button & J_B)) { sfx(SFX_HEART); return; }
        sfx(SFX_MOVE);
        ask = 1;
    }
}

void lap_sign(void) BANKED {
    uint8_t track = run.track[run.race];
    sign(PAGE_LAPS + (track & TRACK_REVERSE ? 1 : 0), TRACK_ID(track), boards.lap[lap_index(track)].name);
}

void season_screen(uint8_t won) BANKED {
    static const char * const labels[NUM_BOARDS] = { "RACE TIME", "DARES WON", "DAMAGE", "CRED EARNED" };
    uint8_t i, y;
    title_page("YOUR SEASON");
    for (i = 0; i < NUM_BOARDS; i++) {
        y = 3 + i * 3;
        print(1, y, labels[i]);
        if (i == BOARD_TIME && !won) print(17, y, "--");
        else print_value(y, i, tally[i]);
        attr_rect(1, y, 18, 1, ranks[i] == NO_RANK ? PAL_UI : 2);
        if (ranks[i] == NO_RANK) continue;
        print(3, y + 1, places[ranks[i]]);
        print(7, y + 1, "PLACE!");
        attr_rect(1, y + 1, 18, 1, 4);
    }
    if (run.plus) print(1, 15, "NG+ DOESN'T RANK");
    else if (run.unranked) print(1, 15, "OLD SAVE: NO RANK");
    else if (!won) print(1, 15, "BEAT ZERO FOR TIME");
    attr_rect(0, 15, 20, 1, 6);
    wait_next();
    for (i = 0; i < NUM_BOARDS; i++)
        if (ranks[i] != NO_RANK) sign(i, ranks[i], boards.score[i][ranks[i]].name);
}
