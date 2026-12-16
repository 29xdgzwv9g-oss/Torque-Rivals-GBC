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

void gain_bond(uint8_t lead) {
    if (lead < NUM_LEADS && lead != run.driver && run.bond[lead] < 3) run.bond[lead]++;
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

/* Fixed ROM: menus, saves and banked race code all read the same table. */
const DriverStats drivers[NUM_DRIVERS] = DRIVERS_INIT;

uint8_t player_armor(void) {
    return CAR_BASE_ARMOR + drivers[run.driver].armor * CAR_ARMOR_STEP +
        run.chassis[CH_PLATING] * CAR_PLATING_STEP -
        (has_mod(MOD_PHANTOM) ? MODS_PHANTOM_PENALTY : 0);
}

static void new_run(uint8_t driver) {
    uint8_t i, hard = run.hard;
    memset(&run, 0, sizeof(run));
    run.hard = hard;
    run.driver = driver;
    run.weapon[FRONT] = drivers[driver].front;
    run.weapon[REAR] = drivers[driver].rear;
    for (i = 0; i < MAX_MODS; i++) run.mods[i] = NO_ITEM;
    run.cred = 60;
    run.seed = (uint16_t)rng() << 8;
    run.seed |= rng();
    run.featured = NO_ITEM;
    if (save.runs_won) {
        run.cred += 100;
    }
    if (save.runs_played < 255) save.runs_played++;
}

static void end_run(uint8_t won) {
    save.has_run = 0;
    if (won) {
        if (save.runs_won < 255) save.runs_won++;
        save.hard_unlocked = 1;
    }
    save_write();
}

static void play_run(void) {
    for (;;) {
        if (run.step != STEP_DRAFT) checkpoint();
        /* Stable route, grid and reward rolls on Continue. */
        rng_seed(run.seed ^ ((uint16_t)run.race << 8) ^ run.step);
        switch (run.step) {
        case STEP_MAP:
            hub_screen();
            route_screen();
            if (run.heat >= MAX_HEAT) bust_screen();
            run.enforcer = run.gauntlet ? 2 :
                (run.quest || run.mutator || rng_range(100) < run.heat * 18);
            run.step = STEP_RACE;
            break;
        case STEP_RACE:
            race_enforcer = run.enforcer;
            choose_rivals(run.race);
            race_intro_screen(run.track);
            race_run(run.track);
            run.elite_reward = run.mutator && !race_retired && cars[PLAYER].finish;
            run.result = results_screen(run.track);
            run.seed = (uint16_t)rng() << 8;
            run.seed |= rng();
            run.step = STEP_DRAFT;
            /* Persist the unlock and rewards while Results is visible,
               even if the player powers off before pressing A. */
            checkpoint();
            while (!(wait_button() & (J_A | J_START)));
            sfx(SFX_OK);
            break;
        case STEP_DRAFT:
            if (run.elite_reward) elite_reward();
            draft_screen();
            run.step = STEP_STOP;
            break;
        case STEP_STOP:
            if (run.result == RESULT_GAMEOVER) {
                story_defeat();
                end_run(0);
                return;
            }
            if (run.result == RESULT_WON) {
                story_ending();
                end_run(1);
                return;
            }
            if (run.stop == STOP_EVENT) story_event();
            else if (run.stop == STOP_MARKET) black_market_screen();
            else if (run.stop == STOP_PIT) pit_screen();
            if (run.result == RESULT_NEXT) run.race++;
            run.step = STEP_MAP;
            break;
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
        switch (title_screen()) {
        case TITLE_NEW:
            run.hard = 0;
            i = driver_select();
            if (i == 0xFF) break;
            new_run(i);
            story_intro();
            play_run();
            break;
        case TITLE_CONTINUE:
            run = save.run;
            play_run();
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
