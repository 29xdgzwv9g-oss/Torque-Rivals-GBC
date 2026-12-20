/* Menus between races: title, driver select, hub, race intro, results, records, options. */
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
#include "story.h"

static const char * const driver_names[] = { "VANCE", "SABLE", "HEX" };
static const char * const full_names[] = { "VANCE ROOK", "SABLE KANE", "HEX" };
static const char * const callsigns[] = { "CROSSFIRE", "NIGHTFALL", "NETRUNNER" };
static const char * const driver_blurb[] = {
    "RAM FOR DAMAGE. +6 BOOST ON HITS.",
    "DRIFT TO CHARGE TURBO FASTER.",
    "NETRUNNER. +2 AMMO PER CRATE.",
};
static const uint8_t place_cred[4] = { 120, 80, 50, 10 };

void driver_name(uint8_t d, char *out) BANKED {
    str_copy(out, driver_names[d]);
}

void fmt_time(uint16_t frames, char *out) BANKED {
    uint16_t tenths = frames / 6;
    uint8_t m = tenths / 600;
    uint8_t s = (tenths / 10) % 60;
    out[0] = '0' + m;
    out[1] = ':';
    out[2] = '0' + s / 10;
    out[3] = '0' + s % 10;
    out[4] = '.';
    out[5] = '0' + tenths % 10;
    out[6] = 0;
}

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

/* Moves a cursor over `count` rows. Returns the row, or 0xFF if B was pressed. */
static uint8_t select_rows(uint8_t x, uint8_t y, uint8_t count, uint8_t start, uint8_t disabled) {
    uint8_t sel = start, old = 0xFF;
    for (;;) {
        if (sel != old) {
            if (old != 0xFF) {
                put_tile(x, y + old, 0);
                attr_rect(x + 1, y + old, 19 - x, 1, old == disabled ? 6 : PAL_UI);
            }
            put_tile(x, y + sel, UI_CURSOR);
            attr_rect(x + 1, y + sel, 19 - x, 1, sel == disabled ? 6 : 2);
            old = sel;
        }
        frame();
        if (joy_pressed & J_UP) { sel = sel ? sel - 1 : count - 1; sfx(SFX_MOVE); }
        if (joy_pressed & J_DOWN) { sel = sel + 1 < count ? sel + 1 : 0; sfx(SFX_MOVE); }
        if (joy_pressed & (J_A | J_START)) {
            if (sel == disabled) { sfx(SFX_DENY); continue; }
            sfx(SFX_OK);
            return sel;
        }
        if (joy_pressed & J_B) { sfx(SFX_DENY); return 0xFF; }
    }
}

uint8_t menu_select(uint8_t x, uint8_t y, uint8_t count, uint8_t start) BANKED {
    return select_rows(x, y, count, start, NO_ITEM);
}

/* ---------------------------------------------------------------- title */
uint8_t title_screen(void) BANKED {
    uint8_t sel;
    begin_screen();
    gfx_load_title();
    print(3, 8, "NEO-KAIDO STREET");
    print(4, 9, "COMBAT LEAGUE");
    attr_rect(3, 8, 16, 2, 3);
    print(6, 11, "NEW RUN");
    print(6, 12, "CONTINUE");
    if (!save.has_run) attr_rect(6, 12, 8, 1, 6);
    print(6, 13, "RECORDS");
    print(6, 14, "OPTIONS");
    print(1, 17, "V2.0   GBC  2026");
    attr_rect(1, 17, 18, 1, 6);
    music_play(SONG_TITLE);
    screen_on();
    for (;;) {
        sel = select_rows(5, 11, 4, save.has_run ? 1 : 0, save.has_run ? NO_ITEM : TITLE_CONTINUE);
        if (sel == 0xFF) continue;
        rng_seed(((uint16_t)DIV_REG << 8) ^ frame_count ^ ((uint16_t)save.runs_played << 4));
        return sel;
    }
}

/* ---------------------------------------------------------------- driver select */
static void draw_driver(uint8_t d) {
    uint8_t i, locked = !(save.unlocked & (1 << d));
    const DriverStats *st = &drivers[d];
    uint8_t bars[4] = { st->speed, st->armor, st->handling, st->ammo };
    static const char * const stat_names[4] = { "SPEED", "ARMOR", "HANDLE", "AMMO" };
    fill_area(0, 1, 20, 16, 0);
    attr_rect(0, 1, 20, 16, PAL_UI);
    gfx_portrait(d, 1, 2);
    print(8, 2, full_names[d]);
    print(8, 3, callsigns[d]);
    attr_rect(8, 2, 11, 1, 3);
    print(8, 4, "<  ");
    print_num(10, 4, d + 1, 1);
    print(11, 4, "/3  >");
    if (locked) {
        print(8, 6, "LOCKED");
        attr_rect(8, 6, 6, 1, 5);
        print_wrap(1, 9, 18, 4, "TAKE HER EVENT. FINISH TOP 2 VS THE ENFORCER.");
        attr_rect(1, 9, 18, 4, 6);
        return;
    }
    for (i = 0; i < 4; i++) {
        print(1, 8 + i, stat_names[i]);
        draw_bar(8, 8 + i, bars[i] * 2, 10);
    }
    weapon_name(st->front, strbuf);
    print(1, 12, "FRONT");
    print(7, 12, strbuf);
    weapon_name(st->rear, strbuf);
    print(1, 13, "REAR");
    print(7, 13, strbuf);
    attr_rect(7, 12, 12, 2, 4);
    print_wrap(1, 14, 18, 3, driver_blurb[d]);
}

uint8_t driver_select(void) BANKED {
    uint8_t d = 0;
    begin_screen();
    title_bar("CHOOSE DRIVER");
    print(0, 17, "A:GO B:BACK");
    if (save.hard_unlocked) print(12, 17, run.hard ? "SEL:HARD" : "SEL:NORM");
    draw_driver(d);
    music_play(SONG_SHOP);
    screen_on();
    for (;;) {
        frame();
        if (joy_pressed & (J_LEFT | J_RIGHT)) {
            d = (joy_pressed & J_RIGHT) ? (d + 1) % NUM_DRIVERS : (d + NUM_DRIVERS - 1) % NUM_DRIVERS;
            sfx(SFX_MOVE);
            draw_driver(d);
        }
        if ((joy_pressed & J_SELECT) && save.hard_unlocked) {
            run.hard ^= 1;
            sfx(SFX_MOVE);
            print(12, 17, run.hard ? "SEL:HARD" : "SEL:NORM");
        }
        if (joy_pressed & J_B) { sfx(SFX_DENY); return 0xFF; }
        if (joy_pressed & (J_A | J_START)) {
            if (!(save.unlocked & (1 << d))) { sfx(SFX_DENY); continue; }
            sfx(SFX_OK);
            return d;
        }
    }
}

/* ---------------------------------------------------------------- hub */
void hub_screen(void) BANKED {
    uint8_t i, j, y = 4;
    begin_screen();
    title_bar(run.race == FINAL_RACE ? "THE FINAL" : "STREET HUB");
    print(0, 1, callsigns[run.driver]);
    print(15, 1, "#");
    print_num(16, 1, run.race + 1, 1);
    print(17, 1, "/7");
    attr_rect(0, 1, 20, 1, 3);
    print(0, 2, "CRED");
    print_num(5, 2, run.cred, 4);
    attr_rect(5, 2, 4, 1, 4);
    print(10, 2, "HEAT");
    for (i = 0; i < MAX_HEAT; i++) put_tile(15 + i, 2, i < run.heat ? UI_HEAT : UI_PIP_EMPTY);
    attr_rect(15, 2, 5, 1, 5);
    print(0, 3, "STRIKES");
    for (i = 0; i < MAX_STRIKES; i++) put_tile(8 + i, 3, i < run.strikes ? UI_STRIKE : UI_PIP_EMPTY);
    attr_rect(8, 3, 3, 1, 5);
    for (i = 0; i < NUM_LEADS; i++) {
        if (i == run.driver) continue;
        print(0, y, driver_names[i]);
        print(6, y, "BOND");
        for (j = 0; j < 3; j++) put_tile(11 + j, y, run.bond[i] > j ? UI_PIP_FULL : UI_PIP_EMPTY);
        print(15, y, PARTNER(i) ? "ALLY" : "2=ON");
        attr_rect(0, y, 20, 1, PARTNER(i) ? 2 : 3);
        print(0, y + 1, i == DRV_VANCE ? "+32 BST +25% BOUNTY" : "MARKET -25% -1 HEAT");
        attr_rect(0, y + 1, 20, 1, PARTNER(i) ? 4 : 6);
        y += 2;
    }
    if (run.quest) print(0, 6, "HEX: TOP 2 VS LAW");
    print(0, 8, "CAR STATUS    HP");
    print_num(17, 8, player_armor(), 2);
    attr_rect(0, 8, 20, 1, 2);
    car_status(9, STATUS_HUB);
    print(12, 17, run.race == FINAL_RACE ? "A:ZERO" : "A:MAP");
    attr_rect(12, 17, 6, 1, 2);
    music_play(run.race == FINAL_RACE ? SONG_RIVAL : SONG_SHOP);
    screen_on();
    while (!(wait_button() & (J_A | J_START)));
    sfx(SFX_OK);
}

/* ---------------------------------------------------------------- race intro */
void race_intro_screen(uint8_t track) BANKED {
    uint8_t i;
    RivalStats rs;
    begin_screen();
    title_bar("NEXT RACE");
    track_name(track, strbuf);
    print((20 - strlen(strbuf)) >> 1, 2, strbuf);
    attr_rect(0, 2, 20, 1, 3);
    if (track == ZERO_POINT) {
        print(1, 4, "BEAT ZERO. FINISH");
        print(1, 5, "FIRST OR RETRY.");
        final_challenge();
    } else {
        print(1, 4, "4 LAPS. TOP 3 OR");
        print(1, 5, "TAKE A STRIKE.");
    }
    print(1, 7, "RIVALS");
    attr_rect(1, 7, 6, 1, 6);
    for (i = 0; i < 3; i++) {
        rival_name(race_rival[i], strbuf);
        print(2, 8 + i, strbuf);
        rival_stats(race_rival[i], &rs);
        weapon_name(rs.front, strbuf);
        print(9, 8 + i, strbuf);
        attr_rect(9, 8 + i, 11, 1, 6);
    }
    if (race_enforcer) {
        print(0, 12, run.gauntlet ? "GAUNTLET: TOP 2!" : "ENFORCER ON PATROL");
        attr_rect(0, 12, 20, 1, 5);
        if (run.mutator) mutator_label(run.mutator, 13);
        if (run.quest) print(0, 14, "HEX: FINISH TOP 2");
        if (run.mutator) {
            driver_name(run.featured, strbuf);
            print(0, 15, strbuf);
            print(6, 15, "BOND  /3");
            print_num(11, 15, run.bond[run.featured], 1);
            if (PARTNER(run.featured)) print(15, 15, "ALLY");
        }
        attr_rect(0, 14, 20, 2, 2);
    }
    if (!race_enforcer) {
        print(1, 12, "B:FRONT  DOWN:REAR");
        print(1, 13, "UP:TURBO  A:GAS");
        print(1, 14, "LIFT TO SLOW DOWN");
        print(1, 15, "GOLD + PIT: REPAIR");
        attr_rect(1, 12, 18, 4, 4);
    }
    print(1, 17, "A:START ENGINES");
    attr_rect(1, 17, 15, 1, 2);
    music_play(track == ZERO_POINT ? SONG_RIVAL : SONG_SHOP);
    screen_on();
    while (!(wait_button() & (J_A | J_START)));
    sfx(SFX_OK);
}

/* ---------------------------------------------------------------- results */
static uint8_t line_y;

static void cred_line(const char *label, int16_t amount) {
    print(2, line_y, label);
    put_tile(12, line_y, amount < 0 ? '-' - 32 : '+' - 32);
    print_num(13, line_y, amount < 0 ? -amount : amount, 4);
    attr_rect(12, line_y, 5, 1, amount < 0 ? 5 : 4);
    line_y++;
}

uint8_t results_screen(uint8_t track) BANKED {
    uint8_t i, j, outcome = RESULT_NEXT, strike = 0;
    int16_t base, total, bonus;
    char tbuf[8];

    begin_screen();
    title_bar("RESULTS");
    for (j = 1; j <= 4; j++) {
        for (i = 0; i < 4; i++) {
            if (race_places[i] != j) continue;
            print_num(2, 1 + j, j, 1);
            if (i == PLAYER) {
                driver_name(run.driver, strbuf);
                print(4, 1 + j, strbuf);
                print(11, 1 + j, "(YOU)");
                attr_rect(2, 1 + j, 16, 1, 2);
            } else {
                rival_name(race_rival[i - 1], strbuf);
                print(4, 1 + j, strbuf);
            }
        }
    }
    if (race_best_lap) {
        fmt_time(race_best_lap, tbuf);
        print(2, 7, "BEST LAP");
        print(11, 7, tbuf);
        if (!save.best_lap[track] || race_best_lap < save.best_lap[track]) {
            save.best_lap[track] = race_best_lap;
            print(2, 8, "NEW TRACK RECORD!");
            attr_rect(2, 8, 17, 1, 3);
        }
    }

    /* Cred */
    line_y = 9;
    base = race_retired ? 0 : place_cred[race_place - 1];
    if (has_mod(MOD_BLOODMONEY)) base *= MODS_BLOOD_MULTIPLIER;
    cred_line("PLACE", base);
    total = base;
    if (race_bounty) { cred_line("WRECKS", race_bounty); total += race_bounty; }
    bonus = 0;
    if (run.elite_reward) bonus += 150;
    if (run.hard) bonus += total >> 1;
    if (bonus) { cred_line("BONUS", bonus); total += bonus; }
    if (race_wrecked) { cred_line("REPAIRS", -(int16_t)race_wrecked * 10); total -= race_wrecked * 10; }

    /* Heat changes */
    if (race_enforcer_down && run.heat) run.heat--;
    if (has_mod(MOD_BLOODMONEY) && run.heat < MAX_HEAT) run.heat++;
    if (run.gauntlet) {
        run.gauntlet = 0;
        if (race_place <= 2 && !race_retired) {
            run.heat = 0;
            cred_line("GAUNTLET", 100);
            total += 100;
        } else {
            run.heat = 3;
            strike = 1;
        }
    }

    /* Strikes and the final */
    if (run.race == FINAL_RACE) {
        if (race_place == 1 && !race_retired) {
            outcome = RESULT_WON;
        } else {
            strike = 1;
        }
    } else if (race_place == 4) {
        strike = 1;
    }
    if (total < 0 && (uint16_t)(-total) > run.cred) run.cred = 0;
    else run.cred += total;
    if (run.cred > 9999) run.cred = 9999;
    extraction_result();

    print(2, line_y, "CRED NOW");
    put_tile(12, line_y, UI_CRED);
    print_num(13, line_y, run.cred, 4);
    attr_rect(2, line_y, 16, 1, 2);

    if (strike) {
        run.strikes++;
        if (run.strikes >= MAX_STRIKES) {
            outcome = RESULT_GAMEOVER;
            print(2, 16, "STRIKE THREE...");
        } else {
            outcome = run.race == FINAL_RACE ? RESULT_RETRY : RESULT_NEXT;
            print(2, 16, "STRIKE!  ");
            print_num(11, 16, run.strikes, 1);
            print(12, 16, "/3");
        }
        attr_rect(2, 16, 16, 1, 5);
        sfx(SFX_DENY);
    } else if (outcome == RESULT_WON) {
        print(2, 16, "CHAMPION!");
        attr_rect(2, 16, 16, 1, 3);
    }
    print(14, 17, "A:OK");
    music_play(SONG_SHOP);
    screen_on();
    return outcome;
}

/* ---------------------------------------------------------------- records */
void records_screen(void) BANKED {
    uint8_t i;
    char tbuf[8];
    static const char * const ending_names[] = { "VAN", "SAB", "DUO", "LAW", "ASH" };
    begin_screen();
    title_bar("RECORDS");
    print(1, 2, "RUNS");
    print_num(7, 2, save.runs_played, 3);
    print(11, 2, "WINS");
    print_num(16, 2, save.runs_won, 3);
    print(1, 3, "ENDINGS");
    for (i = 0; i < NUM_ENDINGS; i++) {
        print(i * 4, 4, ending_names[i]);
        attr_rect(i * 4, 4, 3, 1, (save.endings & (1 << i)) ? 4 : 6);
    }
    print(1, 6, "BEST LAPS");
    attr_rect(1, 6, 9, 1, 3);
    for (i = 0; i < NUM_TRACKS; i++) {
        track_name(i, strbuf);
        strbuf[13] = 0;
        print(0, 7 + i, strbuf);
        if (save.best_lap[i]) {
            fmt_time(save.best_lap[i], tbuf);
            print(14, 7 + i, tbuf);
        } else {
            print(14, 7 + i, "-:--.-");
            attr_rect(14, 7 + i, 6, 1, 6);
        }
    }
    print(1, 17, "B:BACK");
    music_play(SONG_TITLE);
    screen_on();
    wait_button();
}

/* ---------------------------------------------------------------- options */
static void draw_options(void) {
    print(3, 4, "MUSIC");
    print(12, 4, save.music_on ? "ON " : "OFF");
    print(3, 5, "SOUND FX");
    print(12, 5, save.sfx_on ? "ON " : "OFF");
    print(3, 6, "RACE TRACK");
    print_num(14, 6, (uint16_t)(save.race_track + 1), 1);
    print(3, 7, "ERASE SAVE");
    print(3, 8, "BACK");
}

void options_screen(void) BANKED {
    uint8_t sel = 0;
    begin_screen();
    title_bar("OPTIONS");
    draw_options();
    music_play(SONG_TITLE);
    screen_on();
    for (;;) {
        sel = menu_select(2, 4, 5, sel);
        if (sel == 0xFF || sel == 4) break;
        if (sel == 0) {
            save.music_on ^= 1;
            if (!save.music_on) music_stop(); else music_play(SONG_TITLE);
        }
        if (sel == 1) save.sfx_on ^= 1;
        if (sel == 2) {
            save.race_track++;
            if (save.race_track > 2) save.race_track = 0;
        }
        if (sel == 3) {
            print(2, 10, "ERASE EVERYTHING?");
            print(3, 11, "NO");
            print(3, 12, "YES, ERASE");
            attr_rect(2, 10, 17, 1, 5);
            if (menu_select(2, 11, 2, 0) == 1) {
                save_erase();
                print(2, 14, "SAVE ERASED.");
            }
            fill_area(0, 10, 20, 3, 0);
            attr_rect(0, 10, 20, 3, PAL_UI);
        }
        draw_options();
    }
    save_write();
}
