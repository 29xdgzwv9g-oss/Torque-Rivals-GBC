#include "common.h"
#include "gfx.h"
#include "music.h"

RunState run;
SaveData save;

static void vbl_isr(void) {
    SCX_REG = scx_shadow;
    SCY_REG = scy_shadow;
    if (hud_split) SHOW_SPRITES;
}

void main(void) {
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
    CRITICAL { add_VBL(vbl_isr); }
    gfx_load_common();
    cls();
    gfx_load_title();
    print(4, 10, "HELLO, RACER");
    print(3, 12, "BUILD PIPELINE OK");
    music_play(SONG_TITLE);
    DISPLAY_ON;
    while (1) frame();
}
