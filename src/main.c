#include "common.h"
#include "gfx.h"
#include "music.h"
#include "race.h"
#include "screens.h"
#include "save.h"
#include "shop.h"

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
        title_screen();
        run.driver = DRV_KAITO;
#ifndef TW0
#define TW0 W_BLASTER
#define TW1 NO_ITEM
#endif
        run.weapon[0] = TW0;
        run.weapon[1] = TW1;
        for (i = 0; i < MAX_MODS; i++) run.mods[i] = NO_ITEM;
        choose_rivals(run.race);
        race_intro_screen(run.race);
        race_run(run.race);
        results_screen(run.race);
    }
}
