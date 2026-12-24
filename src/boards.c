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
static Lap beaten;                      /* the record you just took */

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
    memcpy(&beaten, l, sizeof(Lap));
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

static void draw_laps(uint8_t reversed) {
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
        attr_rect(12, 3 + i, 3, 1, 2);
        print(20 - secs_text(l->frames / 6, strbuf), 3 + i, strbuf);
    }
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
        else if (page < PAGE_CAREER) draw_laps(page - PAGE_LAPS);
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

/* ---------------------------------------------------------------- a new record */
#define HEAD_TILE   80                  /* ten big letters */
#define VALUE_TILE  120                 /* seven */
#define NAME_TILE   148                 /* three */
#define DONE_EDITING 3
#define LOCKED 30                       /* frames before a button counts, so nobody taps past it */

static void big_text(uint8_t x, uint8_t y, uint8_t tile, const char *s) {
    for (; *s; s++, x += 2, tile += 4) gfx_big_char(x, y, tile, *s);
}

static void center(uint8_t y, const char *s) {
    print((20 - strlen(s)) >> 1, y, s);
}

/* `at` is the letter you are changing, or DONE_EDITING. */
static void draw_name(const char *name, uint8_t at) {
    uint8_t i, x;
    for (i = 0; i < 3; i++) {
        x = 4 + i * 5;
        gfx_big_char(x, 10, NAME_TILE + i * 4, name[i]);
        attr_rect(x, 10, 2, 2, i == at || at == DONE_EDITING ? 2 : PAL_UI);
        fill_area(x, 13, 2, 1, i == at ? UI_HEDGE : 0);
        attr_rect(x, 13, 2, 1, 2);
    }
    fill_area(0, 15, 20, 1, 0);
    if (at == DONE_EDITING) print(0, 17, "B:CHANGE   A:CONFIRM");
    else {
        print(3, 15, "UP/DOWN: LETTER");
        print(0, 17, "B:BACK        A:NEXT");
    }
    attr_rect(0, 17, 20, 1, PAL_UI);
    attr_rect(at == DONE_EDITING ? 11 : 14, 17, at == DONE_EDITING ? 9 : 6, 1, 2);
}

/* A shine runs along the big words and the lights chase each other. It moves
   instead of strobing, so it is easy on the eyes. */
static void sparkle(uint8_t t, uint8_t value_x, uint8_t value_len) {
    uint8_t i, step = t >> 2, row[20];
    if (t & 3) return;
    i = step % 14;
    if (i < 10) attr_rect(i * 2, 0, 2, 2, PAL_UI);
    if (i && i < 11) attr_rect(i * 2 - 2, 0, 2, 2, 2);
    for (i = 0; i < 20; i++) row[i] = (uint8_t)(i - step) & 3 ? 6 : (i & 4 ? 5 : 2);
    VBK_REG = 1;
    set_bkg_tiles(0, 2, 20, 1, row);
    set_bkg_tiles(0, 8, 20, 1, row);
    VBK_REG = 0;
    if (!(step & 3)) attr_rect(value_x, 5, value_len * 2, 2, step & 4 ? 4 : 2);
}

/* Every new record gets this. The first one of a season asks for the letters;
   after that they are filled in and A confirms. `page` is a season board, or
   PAGE_LAPS and up. */
static void sign(uint8_t page, uint8_t row, char *name) {
    uint8_t at = run.name[0] ? DONE_EDITING : 0, held = 0, t = 0, shown = 0, i, x, n, dir;
    char edit[3];
    memcpy(edit, run.name[0] ? run.name : boards.last, 3);
    screen_off();
    cls();
    gfx_menu_palettes();
    if (page < PAGE_LAPS) {
        str_copy(strbuf, places[row]);
        str_copy(strbuf + 3, " PLACE!");
        big_text(0, 0, HEAD_TILE, strbuf);
        center(3, titles[page]);
        n = page == BOARD_TIME ? clock_text(tally[page], strbuf) : num_to_str(strbuf, tally[page]);
    } else {
        big_text(0, 0, HEAD_TILE, "NEW RECORD");
        track_name(row, strbuf);
        center(3, strbuf);
        if (page > PAGE_LAPS) center(4, "REVERSED");
        str_copy(strbuf, "BEATS ");
        memcpy(strbuf + 6, beaten.name, 3);
        strbuf[9] = ' ';
        secs_text(beaten.frames / 6, strbuf + 10);
        center(7, strbuf);
        attr_rect(0, 7, 20, 1, 6);
        n = secs_text(boards.lap[row + (page > PAGE_LAPS ? NUM_TRACKS : 0)].frames / 6, strbuf);
    }
    attr_rect(0, 0, 20, 2, 2);
    attr_rect(0, 3, 20, 2, 3);
    x = 10 - n;
    big_text(x, 5, VALUE_TILE, strbuf);
    fill_area(0, 2, 20, 1, UI_PIP_FULL);
    fill_area(0, 8, 20, 1, UI_PIP_FULL);
    for (i = 0; i < 3; i++) draw_box(3 + i * 5, 9, 4, 4);
    draw_name(edit, at);
    sparkle(0, x, n);
    screen_on();
    for (;;) {
        frame();
        sparkle(++t, x, n);
        if (shown < LOCKED) {
            if (!(shown % 10)) sfx(SFX_LUCKY);
            if (++shown == LOCKED) sfx(SFX_HEART);
            continue;
        }
        if (at == DONE_EDITING) {
            if (joy_pressed & (J_A | J_START)) break;
            if (!joy_pressed) continue;
            at = 0;
            held = 1;                   /* this press only opens the letters */
            sfx(SFX_MOVE);
            draw_name(edit, at);
            continue;
        }
        dir = joy & (J_UP | J_DOWN);
        if (!dir) held = 0;
        else if (++held == 1 || held == 20) {
            if (held == 20) held = 16;
            i = letter_index(edit[at]);
            if (dir & J_UP) i = i + 1 < NUM_LETTERS ? i + 1 : 0;
            else i = i ? i - 1 : NUM_LETTERS - 1;
            edit[at] = letters[i];
        } else if (!joy_pressed) continue;
        if (joy_pressed & J_START) break;
        if (joy_pressed & J_A) {
            if (++at == DONE_EDITING) break;
        } else if (joy_pressed & J_RIGHT) {
            if (at < 2) at++;
        } else if (joy_pressed & (J_B | J_LEFT)) {
            if (at) at--;
        }
        if (dir || joy_pressed) {
            sfx(SFX_MOVE);
            draw_name(edit, at);
        }
    }
    sfx(SFX_HEART);
    memcpy(run.name, edit, 3);
    memcpy(boards.last, edit, 3);
    memcpy(name, edit, 3);
    store();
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
        if (ranks[i] != NO_RANK) {
            sign(i, ranks[i], boards.score[i][ranks[i]].name);
            draw_board(i, ranks[i]);    /* and there you are */
            print(14, 17, "A:NEXT");
            attr_rect(14, 17, 6, 1, 2);
            screen_on();
            for (y = 0;; y++) {
                frame();
                if (joy_pressed & (J_A | J_START)) break;
                if (!(y & 15)) attr_rect(1, 4 + ranks[i] * 2, 8, 1, y & 16 ? PAL_UI : 2);
            }
            sfx(SFX_OK);
        }
}
