/* Menus outside a run: title, car select, how to play, options. */
#pragma bank 255

#include <string.h>
#include "common.h"
#include "gfx.h"
#include "music.h"
#include "race.h"
#include "track.h"
#include "screens.h"
#include "shop.h"
#include "save.h"
#include "boards.h"

static void begin_screen(void) {
    screen_off();
    cls();
    gfx_menu_palettes();
}

static void title_bar(const char *s) {
    fill_area(0, 0, 20, 1, UI_NEON);
    attr_rect(0, 0, 20, 1, 3);
    print((20 - strlen(s)) >> 1, 0, s);
    attr_rect((20 - strlen(s)) >> 1, 0, strlen(s), 1, 2);
}

#define IDLE_FRAMES 1200               /* 20 seconds on the title screen */
static uint16_t idle;                 /* frames until select_rows returns 0xFE; 0 = never */

/* Moves a cursor over `count` rows. `disabled` has a bit per grayed row.
   Returns the row, or 0xFF if B was pressed. */
static uint8_t select_rows(uint8_t x, uint8_t y, uint8_t count, uint8_t start, uint8_t disabled) {
    uint8_t sel = start, old = 0xFF;
    for (;;) {
        if (sel != old) {
            if (old != 0xFF) {
                put_tile(x, y + old, 0);
                attr_rect(x + 1, y + old, 19 - x, 1, (disabled >> old) & 1 ? 6 : PAL_UI);
            }
            put_tile(x, y + sel, UI_CURSOR);
            attr_rect(x + 1, y + sel, 19 - x, 1, (disabled >> sel) & 1 ? 6 : 2);
            old = sel;
        }
        frame();
        if (idle) {
            if (joy) idle = IDLE_FRAMES;
            else if (!--idle) return 0xFE;
        }
        if (joy_pressed & J_UP) { sel = sel ? sel - 1 : count - 1; sfx(SFX_MOVE); }
        if (joy_pressed & J_DOWN) { sel = sel + 1 < count ? sel + 1 : 0; sfx(SFX_MOVE); }
        if (joy_pressed & (J_A | J_START)) {
            if ((disabled >> sel) & 1) { sfx(SFX_DENY); continue; }
            sfx(SFX_OK);
            return sel;
        }
        if (joy_pressed & J_B) { sfx(SFX_DENY); return 0xFF; }
    }
}

uint8_t menu_select(uint8_t x, uint8_t y, uint8_t count, uint8_t start) BANKED {
    return select_rows(x, y, count, start, 0);
}

/* ---------------------------------------------------------------- title */
uint8_t title_screen(void) BANKED {
    uint8_t sel, off = 0;
    begin_screen();
    gfx_load_title();
    print(2, 8, "NEO-KAIDO STREET");
    print(4, 9, "COMBAT LEAGUE");
    attr_rect(2, 8, 16, 2, 3);
    if (!save.plus_unlocked) off |= 1 << TITLE_PLUS;
    if (!save.has_run) off |= 1 << TITLE_CONTINUE;
    print(6, 11, "NEW GAME");
    print(6, 12, "NEW GAME +");
    print(6, 13, "CONTINUE");
    print(6, 14, "HOW TO PLAY");
    print(6, 15, "LEADERBOARDS");
    print(6, 16, "OPTIONS");
    if (off & (1 << TITLE_PLUS)) attr_rect(6, 12, 10, 1, 6);
    if (off & (1 << TITLE_CONTINUE)) attr_rect(6, 13, 8, 1, 6);
    music_play(SONG_TITLE);
    screen_on();
    for (;;) {
        idle = IDLE_FRAMES;
        sel = select_rows(5, 11, 6, save.has_run ? TITLE_CONTINUE : TITLE_NEW, off);
        idle = 0;
        if (sel == 0xFF) continue;
        if (sel == 0xFE) return TITLE_IDLE;
        rng_seed(((uint16_t)DIV_REG << 8) ^ frame_count ^ ((uint16_t)save.runs_played << 4));
        return sel;
    }
}

/* ---------------------------------------------------------------- car select */
static const char * const ride_names[NUM_RIDES] = { "CROSSFIRE", "BRUTE", "STILETTO", "VOLT" };
static const char * const ride_class[NUM_RIDES] = { "ALL-ROUNDER", "ARMY TANK", "SPEED FREAK", "HACKER" };
static const char * const ride_perk[NUM_RIDES] = {
    "HITS FILL YOUR TURBO.",
    "RAM CARS TO WRECK THEM.",
    "QUICKER SLIDE BOOSTS.",
    "MORE LUCKY STRIKES.",
};

static void draw_ride(uint8_t d) {
    uint8_t i, locked = !(save.unlocked & (1 << d));
    const RideStats *st = &rides[d];
    uint8_t bars[4] = { st->speed, st->armor, st->handling, st->ammo };
    static const char * const stat_names[4] = { "SPEED", "ARMOR", "GRIP", "AMMO" };
    fill_area(0, 2, 20, 14, 0);
    attr_rect(0, 2, 20, 14, PAL_UI);
    print(0, 3, "<");
    print(19, 3, ">");
    print(8, 2, ride_names[d]);
    print(8, 3, locked ? "LOCKED" : ride_class[d]);
    attr_rect(8, 2, 11, 1, 2);
    attr_rect(8, 3, 11, 1, locked ? 5 : 3);
    if (locked) {
        print_wrap(1, 6, 18, 4, "TAKE HEX'S JOB AFTER RACE 4.");
        return;
    }
    for (i = 0; i < 4; i++) {
        print(1, 5 + i, stat_names[i]);
        draw_bar(8, 5 + i, bars[i] * 2, 10);
    }
    weapon_name(st->front, strbuf);
    print(1, 10, "GUN");
    print(8, 10, strbuf);
    weapon_name(st->rear, strbuf);
    print(1, 11, "DROP");
    print(8, 11, strbuf);
    attr_rect(8, 10, 12, 2, 2);
    print_wrap(1, 13, 18, 3, ride_perk[d]);
    attr_rect(1, 13, 18, 3, 4);
}

uint8_t ride_select(void) BANKED {
    uint8_t d = 0, t = 0, dir = 0;
    begin_screen();
    title_bar("PICK YOUR CAR");
    gfx_load_cars();
    print(0, 17, "A:DRIVE IT    B:BACK");
    attr_rect(0, 17, 10, 1, 2);
    draw_ride(d);
    gfx_car_palette(0, ride_color(d));
    music_play(SONG_SHOP);
    screen_on();
    for (;;) {
        frame();
        if (!(t++ & 7)) gfx_car_show(d, 28, 24, dir++);
        if (joy_pressed & (J_LEFT | J_RIGHT | J_UP | J_DOWN)) {
            d = (joy_pressed & (J_RIGHT | J_DOWN)) ? (d + 1) % NUM_RIDES : (d + NUM_RIDES - 1) % NUM_RIDES;
            sfx(SFX_MOVE);
            draw_ride(d);
            frame();
            gfx_car_palette(0, ride_color(d));
        }
        if (joy_pressed & J_B) { sfx(SFX_DENY); return NO_ITEM; }
        if (joy_pressed & (J_A | J_START)) {
            if (!(save.unlocked & (1 << d))) { sfx(SFX_DENY); continue; }
            sfx(SFX_OK);
            return d;
        }
    }
}

/* ---------------------------------------------------------------- new game + */
uint8_t plus_screen(void) BANKED {
    begin_screen();
    title_bar("NEW GAME +");
    print_wrap(1, 3, 18, 3, save.champ.step == STEP_END ?
               "KEEP YOUR CAR, PARTS AND CRED." : "START WITH 500 CRED.");
    print_wrap(1, 6, 18, 2, "EVERY TRACK RUNS BACKWARD.");
    print_wrap(1, 9, 18, 2, "RIVALS ARE FASTER AND TOUGHER.");
    attr_rect(1, 3, 18, 2, 4);
    attr_rect(1, 9, 18, 2, 5);
    print(1, 13, "LEVEL");
    print_num(7, 13, save.champ.step != STEP_END ? 1 :
              save.champ.plus < MAX_PLUS ? save.champ.plus + 1 : MAX_PLUS, 1);
    print(8, 13, " OF " STR(MAX_PLUS));
    attr_rect(1, 13, 18, 1, 2);
    print(0, 17, "A:START       B:BACK");
    screen_on();
    if (wait_button() & J_B) { sfx(SFX_MOVE); return 0; }
    sfx(SFX_OK);
    return 1;
}

/* ---------------------------------------------------------------- how to play */
static const char * const help_titles[] = { "CONTROLS", "GO FASTER", "HIT HARDER", "THE SEASON" };
static const char * const help_pages[] = {
    "A      GAS\n\nPAD    STEER\n\nB      SHOOT\n\nDOWN   DROP TRAP\n\nUP     TURBO\n\nTURBO IS READY WHEN T IS GOLD.",
    "SLIDE BOOST\nHOLD A TURN. LET GO ON GOLD SPARKS.\n\n"
    "CHAIN\nSLIDE AGAIN SOON FOR A BIGGER BOOST.\n\n"
    "TURBO\nCUTS THROUGH OIL.",
    "LUCKY STRIKE\nA NEAR MISS CAN HIT FOR DOUBLE. GO FAST FOR MORE LUCK.\n\n"
    "WRECKS\nEACH ONE FILLS YOUR TURBO AND ADDS A FLAME. 3 FLAMES CALL THE ENFORCER.",
    "EARN CRED\nPLACES, WRECKS AND DARES PAY.\n\n"
    "SPEND IT\nTUNE YOUR CAR AFTER EVERY RACE. RIVALS GET FASTER TOO.\n\n"
    "LOSE?\nTAKE A STRIKE AND TRY AGAIN. 3 AND YOU'RE OUT.",
};

void help_screen(void) BANKED {
    uint8_t page = 0;
    for (;;) {
        begin_screen();
        title_bar(help_titles[page]);
        print_wrap(1, 2, 18, 14, help_pages[page]);
        print(0, 17, "B:BACK        A:NEXT");
        print(9, 17, " /4");
        print_num(9, 17, page + 1, 1);
        screen_on();
        if (wait_button() & J_B) return;
        sfx(SFX_MOVE);
        page = (page + 1) & 3;
    }
}

/* ---------------------------------------------------------------- leaving */
/* Between races it is free. In a race it costs what giving up costs, or
   leaving would be a way around every strike. */
uint8_t quit_screen(uint8_t racing) BANKED {
    uint8_t sel;
    title_page("LEAVING?");
    print_wrap(1, 3, 18, 3, racing ? "GIVING UP COSTS A STRIKE." : "YOUR SEASON IS SAVED. PICK CONTINUE LATER.");
    print(3, 8, racing ? "KEEP RACING" : "STAY");
    if (racing) print(3, 9, "GIVE UP");
    print(3, 9 + racing, racing ? "GIVE UP, TO TITLE" : "TITLE SCREEN");
    screen_on();
    sel = menu_select(2, 8, 2 + racing, 0);
    if (sel == 0xFF) sel = 0;
    quit_title = sel == 1 + racing;
    return sel;
}

/* ---------------------------------------------------------------- options */
static void draw_options(void) {
    static const char * const songs[] = { "AUTO  ", "BACH  ", "MOZART", "GRIEG " };
    print(3, 4, "MUSIC");
    print(13, 4, save.music_on ? "ON " : "OFF");
    print(3, 5, "SOUND FX");
    print(13, 5, save.sfx_on ? "ON " : "OFF");
    print(3, 6, "RACE SONG");
    print(13, 6, songs[save.race_song]);
    print(3, 7, "ERASE SAVE");
    print(3, 8, "RESET BOARDS");
    print(3, 9, "BACK");
}

void options_screen(void) BANKED {
    uint8_t sel = 0;
    begin_screen();
    title_bar("OPTIONS");
    draw_options();
    music_play(SONG_TITLE);
    screen_on();
    for (;;) {
        sel = menu_select(2, 4, 6, sel);
        if (sel == 0xFF || sel == 5) break;
        if (sel == 0) {
            save.music_on ^= 1;
            if (!save.music_on) music_stop(); else music_play(SONG_TITLE);
        }
        if (sel == 1) save.sfx_on ^= 1;
        if (sel == 2) {
            save.race_song++;
            if (save.race_song > 3) save.race_song = 0;
        }
        if (sel == 3 || sel == 4) {
            print(2, 11, sel == 3 ? "ERASE YOUR SAVE?" : "ERASE ALL RECORDS?");
            print(3, 12, "NO");
            print(3, 13, "YES, ERASE");
            attr_rect(2, 11, 18, 1, 5);
            fill_area(0, 15, 20, 1, 0);
            if (menu_select(2, 12, 2, 0) == 1) {
                if (sel == 3) save_erase();
                else boards_reset();
                print(2, 15, sel == 3 ? "SAVE ERASED." : "BOARDS RESET.");
            }
            fill_area(0, 11, 20, 3, 0);
            attr_rect(0, 11, 20, 3, PAL_UI);
        }
        draw_options();
    }
    save_write();
}
