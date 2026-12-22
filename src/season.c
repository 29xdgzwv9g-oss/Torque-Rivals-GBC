/* The season: ten races in three acts plus Zero, and the screens on either
   side of each race. */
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

static const char * const acts[] = {
    "ACT 1: NEW GUY", "ACT 2: RIVALS", "ACT 3: THE CHASE", "FINAL: ZERO"
};
/* A name that already says what it does. */
static const char * const twist_names[NUM_TWISTS] = {
    "", "RAIN: SLIPPERY ROAD", "EXTRA SHOCK TRAPS", "TURBO FILLS 4X FAST", "WRECKS PAY TRIPLE", "ENFORCER ON PATROL"
};
static const uint8_t place_cred[3] = { PAY_FIRST, PAY_SECOND, PAY_THIRD };

/* Harbor Loop always opens. Each act shuffles its own circuits; the ninth
   race brings back an early one, run the other way. New Game + flips all. */
void season_start(void) BANKED {
    uint8_t i, a, b, t, twist, last = TW_CLEAR;
    for (i = 0; i < 8; i++) run.track[i] = i;
    for (i = 1; i < 8; i++) {
        a = i < 3 ? 1 : i < 6 ? 3 : 6;
        b = i < 3 ? 2 : i < 6 ? 3 : 2;
        a += rng_range(b);
        t = run.track[i]; run.track[i] = run.track[a]; run.track[a] = t;
    }
    run.track[8] = (1 + rng_range(4)) | TRACK_REVERSE;
    run.track[FINAL_RACE] = ZERO_POINT;
    for (i = 0; i < NUM_RACES; i++) {
        if (run.plus) run.track[i] ^= TRACK_REVERSE;
        twist = TW_CLEAR;
        if (i && i < FINAL_RACE)
            do twist = 1 + rng_range(NUM_TWISTS - 1);
            while (twist == last || (twist == TW_PATROL && i < 3));
        run.twist[i] = last = twist;
    }
}

static void begin_screen(const char *s) {
    screen_off();
    cls();
    gfx_menu_palettes();
    fill_area(0, 0, 20, 1, UI_NEON);
    attr_rect(0, 0, 20, 1, 3);
    print((20 - strlen(s)) >> 1, 0, s);
    attr_rect((20 - strlen(s)) >> 1, 0, strlen(s), 1, 2);
}

void bet_text(char *out) BANKED {
    if (IS_DARE(run.bet)) { dare_name(run.bet, out); return; }
    str_copy(out, run.bet == BET_SABLE ? "BET: BEAT SABLE" :
                  run.bet == BET_WRECKS ? "BET: WRECK 2 CARS" :
                  run.bet == BET_VOLT ? "JOB: TOP 2, GET VOLT" : "");
}

static void draw_strikes(uint8_t x, uint8_t y) {
    uint8_t i;
    for (i = 0; i < MAX_STRIKES; i++) {
        put_tile(x + i, y, i < run.strikes ? UI_STRIKE : UI_PIP_EMPTY);
        attr_rect(x + i, y, 1, 1, i < run.strikes ? 5 : 6);
    }
}

static void draw_intro(void) {
    uint8_t i, t = run.track[run.race];
    RivalStats rs;
    static const char * const goals[] = { "FINISH FIRST", "FINISH TOP 2", "FINISH TOP 3" };
    begin_screen(acts[run.race < 3 ? 0 : run.race < 6 ? 1 : run.race < 9 ? 2 : 3]);
    print(9, 1, "STRIKES");
    attr_rect(9, 1, 7, 1, 6);
    draw_strikes(17, 1);
    print(0, 2, "RACE");
    print_num(5, 2, run.race + 1, 1);
    print(run.race == FINAL_RACE ? 7 : 6, 2, "/" STR(NUM_RACES));
    attr_rect(0, 2, 14, 1, 6);
    draw_hearts(14, 2);

    track_name(TRACK_ID(t), strbuf);
    i = strlen(strbuf);
    print(0, 3, strbuf);
    if (t & TRACK_REVERSE) print(i + 1, 3, i > 12 ? "REV." : "REVERSE");
    attr_rect(0, 3, 20, 1, 2);
    print(0, 4, twist_names[run.twist[run.race]]);
    attr_rect(0, 4, 20, 1, 3);
    print(0, 6, goals[goal_place() - 1]);
    attr_rect(0, 6, 20, 1, 4);

    for (i = 0; i < 3; i++) {
        rival_name(race_rival[i], strbuf);
        print(0, 8 + i, strbuf);
        if (race_rival[i] == RIVAL_SABLE && run.hearts >= HEARTS_ALLY) {
            print(7, 8 + i, "WON'T SHOOT");
            put_tile(19, 8 + i, UI_HEART);
            attr_rect(7, 8 + i, 13, 1, 5);
        } else {
            rival_stats(race_rival[i], &rs);
            rival_weapons(rs.front, rs.rear, strbuf);
            print(7, 8 + i, strbuf);
            attr_rect(7, 8 + i, 13, 1, 6);
        }
    }
    if (CREW_RACE(run.race)) {
        print(0, 7, "ZERO'S CREW: FASTER");
        attr_rect(0, 7, 20, 1, 3);
        print(0, 11, "SABLE: AT ZERO POINT");
        attr_rect(0, 11, 20, 1, 5);
    }
    if (run.bet) {
        bet_text(strbuf);
        print(0, 12, strbuf);
        attr_rect(0, 12, 20, 1, 5);
    }
    race_tip(14);
    attr_rect(0, 14, 20, 2, 3);
    print(0, 17, "A:RACE!     B:MY CAR");
    attr_rect(0, 17, 7, 1, 2);
    screen_on();
}

void race_intro_screen(void) BANKED {
    /* One bet at a time, none on your first night, and Zero is dare enough. */
    uint8_t dares = run.race && run.race < FINAL_RACE && !run.bet;
    if (dares) roll_dares();
    music_play(run.race == FINAL_RACE ? SONG_RIVAL : SONG_SHOP);
    for (;;) {
        draw_intro();
        if (wait_button() & J_B) {
            sfx(SFX_MOVE);
            my_car_screen();
            continue;
        }
        sfx(SFX_OK);
        if (!dares || dare_screen()) break;
    }
}

/* ---------------------------------------------------------------- results */
static void fmt_time(uint16_t frames, char *out) {
    uint16_t tenths = frames / 6;
    uint8_t s = (tenths / 10) % 60;
    out[0] = '0' + tenths / 600;
    out[1] = ':';
    out[2] = '0' + s / 10;
    out[3] = '0' + s % 10;
    out[4] = '.';
    out[5] = '0' + tenths % 10;
    out[6] = 0;
}

static uint8_t line_y;

static void cred_line(const char *label, uint16_t amount) {
    if (!amount) return;
    print(1, line_y, label);
    print(14, line_y, "+");
    print_num(15, line_y, amount, 4);
    attr_rect(14, line_y, 5, 1, 4);
    line_y++;
    change_cred(amount);
}

static uint8_t bet_won(void) {
    uint8_t i;
    if (race_retired) return 0;
    if (run.bet == BET_WRECKS) return race_kills >= 2;
    if (run.bet == BET_VOLT) return race_place <= 2;
    for (i = 0; i < 3; i++)
        if (race_rival[i] == RIVAL_SABLE) return race_place < race_places[i + 1];
    return 0;
}

static void settle_bet(void) {
    uint8_t won = bet_won();
    if (won && run.bet == BET_VOLT) {
        save.unlocked |= 1 << RIDE_VOLT;
        print(1, 13, "VOLT UNLOCKED!");
        print(1, 14, "PICK IT IN NEW GAME");
        attr_rect(1, 14, 19, 1, 2);
    } else if (won) {
        change_hearts(BET_HEARTS);
        print(1, 13, "BET WON!");
        draw_hearts(12, 13);
    } else print(1, 13, run.bet == BET_VOLT ? "JOB FAILED" : "BET LOST");
    attr_rect(1, 13, won && run.bet != BET_VOLT ? 11 : 19, 1, won ? 2 : 6);
    run.bet = BET_NONE;
}

/* Win or lose the race, a dare is settled on the spot. */
static void settle_dare(void) {
    uint8_t won = dare_status(1) == DARE_WON;
    if (won && dare_part != NO_ITEM) {
        run.won = dare_part + 1;
        mod_name(dare_part, strbuf);
        print(1, 14, "WON:");
        print(6, 14, strbuf);
    } else {
        print(1, 14, won ? "DARE WON!" : "DARE LOST");
        if (won) cred_line("DARE", dare_pay);
        else {
            uint8_t loss = dare_part != NO_ITEM ? DARE_LOSE_PART : DARE_LOSE;
            print(14, 14, "-");
            print_num(15, 14, loss, 4);
            change_cred(-(int16_t)loss);
        }
    }
    attr_rect(1, 14, 19, 1, won ? 2 : 6);
    run.bet = BET_NONE;
}

uint8_t results_screen(void) BANKED {
    uint8_t i, j, outcome, id = TRACK_ID(run.track[run.race]);
    uint8_t passed = !race_retired && race_place <= goal_place();
    uint16_t bounty = race_bounty, *best;
    char tbuf[8];

    run.place = race_place;
    begin_screen(passed ? "RACE CLEARED!" : "NOT ENOUGH...");
    for (j = 1; j <= 4; j++)
        for (i = 0; i < 4; i++) {
            if (race_places[i] != j) continue;
            print_num(1, 1 + j, j, 1);
            if (i == PLAYER) str_copy(strbuf, "YOU");
            else rival_name(race_rival[i - 1], strbuf);
            print(3, 1 + j, strbuf);
            attr_rect(1, 1 + j, 18, 1, i == PLAYER ? 2 : j > goal_place() ? 6 : PAL_UI);
        }
    /* The cut, drawn under the last qualifying place. */
    print(11, 1 + goal_place(), "< GOAL");
    if (race_best_lap) {
        best = run.track[run.race] & TRACK_REVERSE ? &save.best_rev[id] : &save.best_lap[id];
        fmt_time(race_best_lap, tbuf);
        if (!*best || race_best_lap < *best) {
            *best = race_best_lap;
            print(13, 7, tbuf);
            print(1, 7, "LAP RECORD!");
            attr_rect(1, 7, 18, 1, 3);
        }
    }

    line_y = 8;
    cred_line("PLACE", race_retired || race_place > 3 ? 0 : place_cred[race_place - 1]);
    cred_line(run.twist[run.race] == TW_BOUNTY ? "WRECKS X3" : "WRECKS", bounty);
    if (IS_DARE(run.bet)) settle_dare();
    print(1, 11, "YOUR CRED");
    put_tile(14, 11, UI_CRED);
    print_num(15, 11, run.cred, 4);
    attr_rect(1, 11, 18, 1, 2);

    if (passed) {
        if (run.bet) settle_bet();
        outcome = run.race == FINAL_RACE ? RESULT_WON : RESULT_NEXT;
        if (outcome == RESULT_WON) print(1, 15, "ZERO IS BEATEN!");
        else if (run.strikes && run.race == FINAL_RACE - 1) {
            /* Everyone who gets here has three real tries at Zero. */
            print(1, 15, "STRIKES WIPED CLEAN");
            run.strikes = 0;
        } else if (run.strikes && run.race % 3 == 2) {
            print(1, 15, "ACT OVER! -1 STRIKE");
            run.strikes--;
        }
        attr_rect(1, 15, 19, 1, 3);
        sfx(SFX_HEART);
    } else {
        if (run.retries < 99) run.retries++;
        run.strikes++;
        outcome = run.strikes >= MAX_STRIKES ? RESULT_GAMEOVER : RESULT_RETRY;
        print(1, 13, outcome == RESULT_GAMEOVER ? "STRIKE THREE..." : "STRIKE!");
        attr_rect(1, 13, 15, 1, 5);
        draw_strikes(17, 13);
        if (outcome == RESULT_RETRY) print(1, 15, "TUNE UP. TRY AGAIN.");
        sfx(SFX_DENY);
    }
    print(14, 17, "A:NEXT");
    attr_rect(14, 17, 6, 1, 2);
    music_play(SONG_SHOP);
    screen_on();
    return outcome;
}

/* ---------------------------------------------------------------- records */
void records_screen(void) BANKED {
    uint8_t i, rev = 0;
    uint16_t lap;
    char tbuf[8];
    music_play(SONG_TITLE);
    for (;;) {
        begin_screen("RECORDS");
        print(0, 1, "RUNS     WINS");
        print_num(5, 1, save.runs_played, 3);
        print_num(14, 1, save.runs_won, 3);
        print(0, 2, "BEST TOTAL CRED");
        print_num(16, 2, save.best_score, 4);
        for (i = 0; i < NUM_ENDINGS; i++) {
            ending_name(i, strbuf);
            print(2, 3 + i, save.endings & (1 << i) ? strbuf : "ENDING: ???");
            put_tile(0, 3 + i, save.endings & (1 << i) ? UI_HEART : UI_HEART_EMPTY);
            attr_rect(0, 3 + i, 20, 1, save.endings & (1 << i) ? 5 : 6);
        }
        print(0, 7, rev ? "BEST LAPS, REVERSED" : "BEST LAPS");
        attr_rect(0, 7, 20, 1, 3);
        for (i = 0; i < NUM_TRACKS; i++) {
            track_name(i, strbuf);
            strbuf[13] = 0;
            print(0, 8 + i, strbuf);
            lap = rev ? save.best_rev[i] : save.best_lap[i];
            if (lap) fmt_time(lap, tbuf);
            print(14, 8 + i, lap ? tbuf : "-:--.-");
            if (!lap) attr_rect(14, 8 + i, 6, 1, 6);
        }
        print(0, 17, "B:BACK     A:REVERSE");
        if (rev) print(11, 17, "A:FORWARD");
        screen_on();
        if (wait_button() & J_B) return;
        sfx(SFX_MOVE);
        rev ^= 1;
    }
}
