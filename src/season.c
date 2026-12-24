/* The season: ten races in three acts plus Zero, and the results of each. */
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

/* What a place pays. Clear the race and each act adds more: the bets around
   the track grow as the season does. */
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

void bet_text(char *out) BANKED {
    if (IS_DARE(run.bet)) { dare_name(run.bet, out); return; }
    str_copy(out, run.bet == BET_SABLE ? "BET: BEAT SABLE" :
                  run.bet == BET_WRECKS ? "BET: WRECK 2 CARS" :
                  run.bet == BET_VOLT ? "JOB: TOP 2, GET VOLT" : "");
}

void draw_strikes(uint8_t x, uint8_t y) BANKED {
    uint8_t i;
    for (i = 0; i < MAX_STRIKES; i++) {
        put_tile(x + i, y, i < run.strikes ? UI_STRIKE : UI_PIP_EMPTY);
        attr_rect(x + i, y, 1, 1, i < run.strikes ? 5 : 6);
    }
}

/* ---------------------------------------------------------------- results */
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

/* Say what lost it, so nobody has to guess. */
static void dare_reason(void) {
    char *s = strbuf;
    uint8_t done = 0, goal = 0;
    if (run.bet == DARE_WRECKS) { done = race_kills; goal = DARE_WRECK_GOAL; }
    else if (run.bet == DARE_LUCKY) { done = race_lucky; goal = DARE_LUCKY_GOAL; }
    else if (run.bet == DARE_SLIDES) { done = race_slides; goal = DARE_SLIDE_GOAL; }
    if (goal) {
        str_copy(s, "YOU GOT ");
        s += 8;
        s += num_to_str(s, done);
        str_copy(s, " OF ");
        num_to_str(s + 4, goal);
    } else if (run.bet == DARE_SAFE) str_copy(s, "YOU GOT WRECKED");
    else if (run.bet == DARE_NO_GUN && race_fired) str_copy(s, "YOU FIRED YOUR GUN");
    else if (run.bet == DARE_NO_TURBO && race_turbo) str_copy(s, "YOU USED TURBO");
    else if (race_place > 1) {
        str_copy(s, race_place == 2 ? "YOU CAME IN 2ND" : "YOU CAME IN 3RD");
    } else str_copy(s, "YOU LOST THE LEAD");
    print(1, 13, strbuf);
    attr_rect(1, 13, 19, 1, 6);
}

/* Win or lose the race, a dare is settled on the spot. */
static void settle_dare(uint8_t passed) {
    uint8_t won = dare_status(1) == DARE_WON;
    if (won) run.dares++;
    if (won && dare_part != NO_ITEM) {
        uint8_t slot = free_slot();
        if (slot != NO_ITEM) run.mods[slot] = dare_part;    /* on the car right away */
        else run.won = dare_part + 1;                       /* full: you choose in the garage */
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
            if (passed) dare_reason();      /* that row shows the strike if not */
        }
    }
    attr_rect(1, 14, 19, 1, won ? 2 : 6);
    run.bet = BET_NONE;
}

uint8_t results_screen(void) BANKED {
    uint8_t i, j, outcome;
    uint8_t passed = !race_retired && race_place <= goal_place();
    uint16_t bounty = race_bounty;

    run.place = race_place;
    run.time += race_frames;
    run.damage += race_damage;
    title_page(passed ? "RACE CLEARED!" : "NOT ENOUGH...");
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
    race_record = lap_submit(run.track[run.race], race_best_lap);
    if (race_record) {
        lap_text(run.track[run.race], strbuf);
        print(1, 7, "LAP RECORD!");
        print(15, 7, strbuf + 15);
        attr_rect(1, 7, 18, 1, 3);
    }

    line_y = 8;
    cred_line("PLACE", race_retired || race_place > 3 ? 0 :
              place_cred[race_place - 1] + (passed ? run.race / 3 * PAY_ACT : 0));
    cred_line(run.twist[run.race] == TW_BOUNTY ? "WRECKS X3" : "WRECKS", bounty);
    if (race_duel && race_place < race_places[race_duel]) cred_line("DUEL WON", DUEL_PAY);
    if (IS_DARE(run.bet)) settle_dare(passed);
    print(1, 12, "YOUR CRED");
    put_tile(14, 12, UI_CRED);
    print_num(15, 12, run.cred, 4);
    attr_rect(1, 12, 18, 1, 2);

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
