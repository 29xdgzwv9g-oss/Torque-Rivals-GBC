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

int8_t top_faction(void) {
    uint8_t i;
    int8_t best = 0;
    for (i = 1; i < NUM_FACTIONS; i++)
        if (run.faction[i] > run.faction[best]) best = i;
    return best;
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

/* Old runs have one arbitrary weapon (Hex: two). Prefer the first if
   both belong in the same slot. Keep the battery layout and records. */
static void restore_loadout(void) {
    uint8_t i = 2, w;
    run.weapon[FRONT] = drivers[run.driver].front;
    run.weapon[REAR] = drivers[run.driver].rear;
    while (i) {
        w = save.run.weapon[--i];
        if (w < NUM_WEAPONS) run.weapon[WEAPON_SLOT(w)] = w;
    }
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
    if (save.runs_won) {
        run.flags |= FLAG_VETERAN;
        run.cred += 100;
    }
    if (save.runs_played < 255) save.runs_played++;
}

static void end_run(uint8_t won) {
    save.has_run = 0;
    if (won) {
        if (save.runs_won < 255) save.runs_won++;
        save.unlocked |= 1 << DRV_TETSU;
        save.hard_unlocked = 1;
    }
    save_write();
}

static void play_run(void) {
    uint8_t outcome;
    for (;;) {
        save.run = run;
        save.has_run = 1;
        save_write();
        if (run.heat >= MAX_HEAT && !(run.flags & FLAG_GAUNTLET)) bust_screen();
        hub_screen();
        story_event();
        if (run.flags & FLAG_GAUNTLET) race_enforcer = 2;
        else race_enforcer = rng_range(100) < run.heat * 18 ? 1 : 0;
        choose_rivals(run.race);
        race_intro_screen(run.race);
        race_run(run.race);
        outcome = results_screen(run.race);
        if (outcome == RESULT_GAMEOVER) {
            story_defeat();
            end_run(0);
            return;
        }
        if (outcome == RESULT_WON) {
            story_ending();
            end_run(1);
            return;
        }
        if (outcome == RESULT_NEXT) run.race++;
        garage_screen();
        if (rng_range(100) < 65) black_market_screen();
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
            restore_loadout();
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
