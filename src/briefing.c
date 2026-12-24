/* Before each race: the track, then who is on the grid. */
#pragma bank 255

#include <string.h>
#include "common.h"
#include "gfx.h"
#include "music.h"
#include "race.h"
#include "track.h"
#include "screens.h"
#include "shop.h"
#include "story.h"
#include "boards.h"

static const char * const acts[] = {
    "ACT 1: NEW GUY", "ACT 2: RIVALS", "ACT 3: THE CHASE", "FINAL: ZERO"
};
/* A name that already says what it does. */
static const char * const twist_names[NUM_TWISTS] = {
    "", "RAIN: SLIPPERY ROAD", "EXTRA SHOCK TRAPS", "TURBO FILLS 4X FAST", "WRECKS PAY TRIPLE", "ENFORCER ON PATROL"
};

/* ---------------------------------------------------------------- the track */
#define MAP_COLS 15         /* the map, left of a narrow column of facts */
#define MAP_ROWS 10
#define MAP_Y    7
#define MAP_TILE 80         /* 150 tiles, over the portraits and cars */
#define DOT_TILE 230
#define VRAM(tile) ((uint8_t *)0x8000 + ((uint16_t)(tile) << 4))

/* Road white, finish line gold, walls as a thin outline. */
static const uint8_t map_color[24] = {
    3, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,     /* the district's own */
    1, 3, 3, 3, 2, 3, 3, 3
};
static const uint8_t twice[16] = {      /* four pixels become eight */
    0x00, 0x03, 0x0C, 0x0F, 0x30, 0x33, 0x3C, 0x3F, 0xC0, 0xC3, 0xCC, 0xCF, 0xF0, 0xF3, 0xFC, 0xFF
};
static uint8_t left, top;               /* the map's first cell... */
static uint8_t map_x, map_y;            /* ...and where it lands, in pixels */

/* The font at double size, straight onto the sky, with a dark edge all the way
   round so the name reads over any picture. The screen is off. */
static void big_letter(char c, uint8_t x, uint8_t y) {
    uint8_t glyph[16], lit[10], edge[8], half, row, on, off;
    uint8_t *p;
    VBK_REG = 0;
    memcpy(glyph, VRAM(c - 32), 16);
    VBK_REG = 1;
    lit[0] = lit[9] = 0;
    for (row = 0; row < 8; row++) lit[row + 1] = glyph[row << 1] & glyph[(row << 1) + 1];
    for (row = 0; row < 8; row++) {
        on = lit[row] | lit[row + 1] | lit[row + 2];
        edge[row] = on | (on << 1) | (on >> 1);
    }
    for (half = 0; half < 2; half++)
        for (row = 0; row < 16; row++) {
            on = lit[(row >> 1) + 1];
            off = edge[row >> 1];
            if (!half) { on >>= 4; off >>= 4; }
            on = twice[on & 15];
            off = ~twice[off & 15];
            p = VRAM(BACKDROP_TILE + (y + (row >> 3)) * 20 + x + half) + ((row & 7) << 1);
            p[0] = (p[0] & off) | on;
            p[1] = (p[1] & off) | on;
        }
    VBK_REG = 0;
}

static void big_word(const char *s, uint8_t n, uint8_t y) {
    uint8_t x = 10 - n;
    while (n--) {
        big_letter(*s++, x, y);
        x += 2;
    }
}

/* Two lines: the last word goes below the rest. */
static void big_name(uint8_t id) {
    uint8_t i, n, gap = 0;
    track_name(id, strbuf);
    n = strlen(strbuf);
    for (i = 0; i < n; i++) if (strbuf[i] == ' ') gap = i;
    big_word(strbuf, gap, 0);
    big_word(strbuf + gap + 1, n - gap - 1, 2);
}

/* Two pixels per cell, cut down to the road and its walls. A map row can run
   up to three cells into the next one, which starts with the same empty edge. */
static void draw_map(void) {
    uint8_t x, y, k, c, lo, hi, right = 0, bottom = 0, cols, rows;
    const uint8_t *m;
    uint8_t *p, *line_p;
    left = top = 255;
    for (y = 0; y < track_h; y++) {
        m = track_map + track_row[y];
        for (x = 0; x < track_w && !map_color[m[x]]; x++);
        if (x == track_w) continue;
        if (x < left) left = x;
        for (x = track_w - 1; x > right && !map_color[m[x]]; x--);
        if (x > right) right = x;
        if (top == 255) top = y;
        bottom = y;
    }
    cols = (right - left + 4) >> 2;
    rows = (bottom - top + 4) >> 2;
    map_x = (MAP_COLS - cols) >> 1;
    map_y = MAP_Y + ((MAP_ROWS - rows) >> 1);
    attr_rect(0, MAP_Y, MAP_COLS, MAP_ROWS, 1);
    memset(VRAM(MAP_TILE), 0, MAP_COLS * MAP_ROWS * 16);
    line_p = VRAM(MAP_TILE);
    for (y = 0; y <= bottom - top; y++) {
        m = track_map + track_row[top + y] + left;
        p = line_p;
        for (x = cols; x; x--) {
            lo = hi = 0;
            for (k = 4; k; k--) {
                c = map_color[*m++];
                lo <<= 1;
                hi <<= 1;
                if (c & 1) lo++;
                if (c & 2) hi++;
            }
            lo = twice[lo];
            hi = twice[hi];
            *p++ = lo; *p++ = hi; *p++ = lo; *p++ = hi;
            p += 12;
        }
        line_p += 4;
        if ((y & 3) == 3) line_p += (uint16_t)(cols - 1) << 4;
    }
    for (y = 0, k = MAP_TILE; y < rows; y++)
        for (x = 0; x < cols; x++) put_tile(map_x + x, map_y + y, k++);
    map_x <<= 3;
    map_y <<= 3;
}

static uint8_t dot_x, dot_y, dot_gate;

static uint8_t gate_x(uint8_t n) { return map_x + (uint8_t)(wp_x[n] >> 3) - (left << 1); }
static uint8_t gate_y(uint8_t n) { return map_y + (uint8_t)(wp_y[n] >> 3) - (top << 1); }

/* Your car's color laps the map, the way you will drive it. */
static void move_dot(void) {
    uint8_t x = gate_x(dot_gate), y = gate_y(dot_gate);
    if (dot_x < x) dot_x++;
    else if (dot_x > x) dot_x--;
    if (dot_y < y) dot_y++;
    else if (dot_y > y) dot_y--;
    if (dot_x == x && dot_y == y && ++dot_gate == wp_count) dot_gate = 0;
    move_sprite(0, dot_x + 5, dot_y + 13);
}

static void fact(uint8_t y, const char *s, uint8_t pal) {
    print(15, y, s);
    attr_rect(15, y, 5, 1, pal);
}

static void draw_track(void) {
    static const uint8_t dot[16] = {
        0x3C, 0x00, 0x7E, 0x3C, 0xE7, 0x7E, 0xC3, 0x7E, 0xC3, 0x7E, 0xE7, 0x7E, 0x7E, 0x3C, 0x3C, 0x00
    };
    static const char * const goals[] = { "WIN!", "TOP 2", "TOP 3" };
    uint8_t t = run.track[run.race], y;
    char *s;
    track_load(t, 0);           /* slow, so before the screen goes dark */
    screen_off();
    cls();
    gfx_menu_palettes();
    gfx_backdrop(TRACK_ID(t));
    big_name(TRACK_ID(t));
    draw_map();
    memset(VRAM(DOT_TILE), 0, 32);
    memcpy(VRAM(DOT_TILE), dot, 16);
    gfx_car_palette(0, ride_color(run.ride));
    set_sprite_tile(0, DOT_TILE);
    set_sprite_prop(0, 0);
    dot_x = gate_x(0);
    dot_y = gate_y(0);
    dot_gate = 1;

    y = 8;
    if (t & TRACK_REVERSE) {
        y = 7;
        /* Race 9 is always a track you raced earlier this season. */
        if (!run.plus) fact(y++, "AGAIN", 5);
        fact(y++, "BACK-", 5);
        fact(y++, "WARD!", 5);
    }
    fact(y, "RACE", PAL_UI);
    str_copy(strbuf + num_to_str(strbuf, run.race + 1), "/" STR(NUM_RACES));
    fact(y + 1, strbuf, PAL_UI);
    fact(y + 2 > 11 ? y + 2 : 11, goals[goal_place() - 1], 4);
    lap_text(t, strbuf);                    /* "LAP RECORD ZER 21.4" */
    s = strbuf + 11;
    s[3] = 0;
    fact(13, "BEST", 3);
    fact(14, s, 3);
    fact(15, s + 4, 3);
    print(0, 17, "A:NEXT      B:MY CAR");
    attr_rect(0, 17, 6, 1, 2);
    screen_on();
}

/* ---------------------------------------------------------------- the rivals */
/* The faces take palettes 1 to 6, two each, so text has two: ice and gold. */
#define ACCENT PAL_PORTRAIT

static uint8_t line_y;

static void line(const char *s, uint8_t pal) {
    if (!*s) return;
    print((20 - strlen(s)) >> 1, line_y, s);
    attr_rect(0, line_y++, 20, 1, pal);
}

/* The icon, then the first word of the name: "RAIL GUN" is just RAIL here. */
static void arm(uint8_t x, uint8_t y, uint8_t id) {
    char *s;
    put_icon(x, y, ICON_WEAPON + id, ACCENT);
    weapon_name(id, strbuf);
    for (s = strbuf; *s; s++) if (*s == ' ') { *s = 0; break; }
    print(x + 1, y, strbuf);
}

/* "KAGE [icon]RAIL [icon]MINES": each icon stands right before its word. */
static void arms(uint8_t y, uint8_t rival) {
    RivalStats rs;
    print(0, y, strbuf);
    if (rival == RIVAL_SABLE && run.hearts >= HEARTS_ALLY) {
        put_tile(6, y, UI_HEART);
        attr_rect(6, y, 1, 1, ACCENT);
        print(8, y, "WON'T SHOOT");
        return;
    }
    rival_stats(rival, &rs);
    arm(5, y, rs.front);
    arm(13, y, rs.rear);
}

static void draw_rivals(void) {
    static const char * const goals[] = { "WIN!", "TOP 2", "TOP 3" };
    uint8_t i, x;
    title_page(acts[run.race < 3 ? 0 : run.race < 6 ? 1 : run.race < 9 ? 2 : 3]);
    gfx_accent_palette();
    attr_rect(0, 0, 20, 1, ACCENT);
    print(0, 1, "STRIKES");
    draw_strikes(8, 1);
    print(15, 1, goals[goal_place() - 1]);
    attr_rect(8, 1, 12, 1, ACCENT);
    for (i = 0, x = 0; i < 3; i++, x += 7) {
        gfx_face(race_rival[i], x, 2, i);
        rival_name(race_rival[i], strbuf);
        print(x + ((6 - strlen(strbuf)) >> 1), 8, strbuf);
        attr_rect(x, 8, 6, 1, ACCENT);
        arms(9 + i, race_rival[i]);
    }
    line_y = CREW_RACE(run.race) ? 12 : 13;     /* those two have more to say */
    print(0, line_y, "SABLE'S HEART");
    draw_hearts(14, line_y);
    attr_rect(14, line_y++, 6, 1, ACCENT);
    line(twist_names[run.twist[run.race]], PAL_UI);
    if (CREW_RACE(run.race)) {
        line("ZERO'S CREW: FASTER", PAL_UI);
        line("SABLE: AT ZERO POINT", PAL_UI);
    }
    if (run.bet) {
        bet_text(strbuf);
        line(strbuf, ACCENT);
    }
    if (line_y <= 15) race_tip(15);
    print(0, 17, "A:RACE!     B:MY CAR");
    attr_rect(0, 17, 7, 1, ACCENT);
    screen_on();
}

void race_intro_screen(void) BANKED {
    /* One bet at a time, none on your first night, and Zero is dare enough. */
    uint8_t dares = run.race && run.race < FINAL_RACE && !run.bet, page = 0;
    if (dares) roll_dares();
    music_play(run.race == FINAL_RACE ? SONG_RIVAL : SONG_SHOP);
    for (;;) {
        if (page) draw_rivals();
        else draw_track();
        do {
            frame();
            if (!page) move_dot();
        } while (!(joy_pressed & (J_A | J_B | J_START)));
        if (joy_pressed & J_B) {
            sfx(SFX_MOVE);
            if (my_car_screen()) return;
            continue;
        }
        sfx(SFX_OK);
        if (!page) page = 1;
        else if (!dares || dare_screen()) return;
    }
}
