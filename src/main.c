#include "common.h"
#include "gfx.h"
#include "music.h"
#include "race.h"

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

    while (1) {
        screen_off();
        cls();
        gfx_menu_palettes();
        gfx_load_title();
        print(5, 11, "PRESS START");
        music_play(SONG_TITLE);
        screen_on();
        while (!(joy_pressed & J_START)) frame();
        run.driver = DRV_KAITO;
        run.weapon[0] = W_BLASTER;
        run.weapon[1] = NO_ITEM;
        for (i = 0; i < MAX_MODS; i++) run.mods[i] = NO_ITEM;
        race_run(0);
    }
}
