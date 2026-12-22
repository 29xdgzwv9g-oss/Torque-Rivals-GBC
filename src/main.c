#include <string.h>
#include "common.h"
#include "gfx.h"
#include "music.h"
#include "race.h"
#include "screens.h"
#include "save.h"
#include "shop.h"
#include "story.h"

RunState run;
SaveData save;

uint8_t  race_enforcer;
uint8_t  race_place;
uint8_t  race_kills;
uint8_t  race_wrecked;
uint8_t  race_enforcer_down;
uint8_t  race_lucky;
uint16_t race_bounty;
uint16_t race_best_lap;
uint8_t  race_retired;

static void vbl_isr(void) {
    SCX_REG = scx_shadow;
    SCY_REG = scy_shadow;
    if (hud_split) SHOW_SPRITES;
    music_update();
}

static void lcd_isr(void) {
    if (hud_split) HIDE_SPRITES;
}

static void checkpoint(void) {
    save.run = run;
    save.has_run = 1;
    save_write();
}

uint8_t has_mod(uint8_t mod) {
    uint8_t i;
    for (i = 0; i < MAX_MODS; i++)
        if (run.mods[i] == mod) return 1;
    return 0;
}

/* Fixed ROM: menus, saves and banked race code all read the same tables. */
const RideStats rides[NUM_RIDES] = RIDES_INIT;
static const uint8_t mod_classes[NUM_MODS] = {
    CLASS_ATTACK, CLASS_ATTACK, CLASS_ATTACK, CLASS_SPEED, CLASS_SPEED, CLASS_SPEED,
    CLASS_ARMOR, CLASS_ARMOR, CLASS_ARMOR,
    CLASS_ATTACK, CLASS_ATTACK, CLASS_SPEED, CLASS_ARMOR,
    CLASS_ATTACK, CLASS_SPEED, CLASS_ARMOR
};

uint8_t mod_class(uint8_t mod) {
    return mod_classes[mod];
}

uint8_t class_count(uint8_t cls) {
    uint8_t i, n = 0;
    for (i = 0; i < MAX_MODS; i++)
        if (run.mods[i] != NO_ITEM && mod_classes[run.mods[i]] == cls) n++;
    return n;
}

uint8_t player_armor(void) {
    return CAR_BASE_ARMOR + rides[run.ride].armor * CAR_ARMOR_STEP +
        run.tune[CH_PLATING] * CAR_PLATING_STEP +
        (class_count(CLASS_ARMOR) >= 2 ? MODS_SET_ARMOR : 0) -
        (has_mod(MOD_PHANTOM) ? MODS_PHANTOM_PENALTY : 0);
}

void change_hearts(int8_t n) {
    n += run.hearts;
    run.hearts = n < 0 ? 0 : n > MAX_HEARTS ? MAX_HEARTS : n;
}

void change_cred(int16_t n) {
    if (n > 0) run.score += n;
    n += run.cred;
    run.cred = n < 0 ? 0 : n > MAX_CRED ? MAX_CRED : n;
}

/* Place needed to move on. Three acts, then Zero. */
uint8_t goal_place(void) {
    return run.race == FINAL_RACE ? 1 : run.race >= 6 ? 2 : 3;
}

static void new_run(uint8_t ride, uint8_t plus) {
    uint8_t i;
    memset(&run, 0, sizeof(run));
    run.plus = plus;
    run.ride = ride;
    run.weapon[FRONT] = rides[ride].front;
    run.weapon[REAR] = rides[ride].rear;
    for (i = 0; i < MAX_MODS; i++) run.mods[i] = NO_ITEM;
    run.cred = 60;
    season_start();
    run.seed = (uint16_t)rng() << 8;
    run.seed |= rng();
    if (save.runs_played < 255) save.runs_played++;
}

static void end_run(uint8_t won) {
    save.has_run = 0;
    if (run.score > save.best_score) save.best_score = run.score;
    if (won) {
        if (save.runs_won < 255) save.runs_won++;
        save.plus_unlocked = 1;
    }
    save_write();
}

/* Race, one garage choice, sometimes a scene, next race. A failed race goes
   straight back to its own start line. */
static void play_run(void) {
    for (;;) {
        checkpoint();
        /* Stable grid and garage rolls on Continue. */
        rng_seed(run.seed ^ ((uint16_t)run.race << 8) ^ run.step);
        switch (run.step) {
        case STEP_RACE:
            race_enforcer = run.twist[run.race] == TW_PATROL || run.bet == BET_VOLT;
            choose_rivals();
            race_intro_screen();
            race_run(run.track[run.race]);
            run.result = results_screen();
            run.seed = (uint16_t)rng() << 8;
            run.seed |= rng();
            run.step = run.result == RESULT_RETRY ? STEP_RACE :
                       run.result == RESULT_NEXT ? STEP_GARAGE : STEP_END;
            /* Persist the outcome while Results is visible, even if the
               player powers off before pressing A. */
            checkpoint();
            while (!(wait_button() & (J_A | J_START)));
            sfx(SFX_OK);
            break;
        case STEP_GARAGE:
            garage_screen();
            run.step = STEP_STORY;
            break;
        case STEP_STORY:
            story_event();
            run.race++;
            run.step = STEP_RACE;
            break;
        default:
            if (run.result == RESULT_WON) story_ending();
            else story_defeat();
            end_run(run.result == RESULT_WON);
            return;
        }
    }
}

void main(void) {
    uint8_t i;
    if (_cpu != CGB_TYPE) {
        while (1) vsync();
    }
    cpu_fast();
    DISPLAY_OFF;
    LCDC_REG |= LCDCF_BG8000;
    SPRITES_8x16;
    SHOW_BKG;
    SHOW_SPRITES;
    save.music_on = save.sfx_on = 1;
    sound_init();
    CRITICAL {
        add_VBL(vbl_isr);
        add_LCD(lcd_isr);
        STAT_REG = STATF_LYC;
        LYC_REG = 127;
    }
    set_interrupts(VBL_IFLAG | LCD_IFLAG);
    gfx_load_common();

    save_load();
    while (1) {
        uint8_t pick = title_screen();
        switch (pick) {
        case TITLE_NEW:
        case TITLE_PLUS:
            i = ride_select();
            if (i == NO_ITEM) break;
            new_run(i, pick == TITLE_PLUS);
            story_intro();
            play_run();
            break;
        case TITLE_CONTINUE:
            run = save.run;
            play_run();
            break;
        case TITLE_HELP:
            help_screen();
            break;
        case TITLE_RECORDS:
            records_screen();
            break;
        default:
            options_screen();
            break;
        }
    }
}
