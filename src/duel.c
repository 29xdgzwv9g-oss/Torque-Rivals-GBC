/* The last-lap duel: the race holds its breath while a rival calls you out. */
#pragma bank 255

#include <string.h>
#include "common.h"
#include "gfx.h"
#include "music.h"
#include "race.h"
#include "story.h"
#include "duel.h"

#define PANEL_TOP 80        /* the window's top line when the panel is up */
#define HUD_TOP   128

static void win_text(uint8_t x, uint8_t y, const char *s) {
    uint8_t row[13], n = 0;
    while (*s && n < 13) row[n++] = (uint8_t)*s++ - 32;
    if (n) set_win_tiles(x, y, n, 1, row);
}

/* Words that fit thirteen across, on up to three rows. */
static void win_wrap(const char *s) {
    char row[14];
    uint8_t y = 3, n = 0, len;
    while (*s) {
        for (len = 0; s[len] && s[len] != ' '; len++);
        if (n && n + 1 + len > 13) {
            row[n] = 0;
            win_text(7, y++, row);
            n = 0;
        }
        if (n) row[n++] = ' ';
        memcpy(row + n, s, len);
        n += len;
        s += len;
        if (*s) s++;
    }
    row[n] = 0;
    win_text(7, y, row);
}

/* The status bar rides up on top of the panel; sprites stop above it. */
static void panel_at(uint8_t y) {
    frame();
    move_win(7, y);
    LYC_REG = y - 1;
}

void duel_call(uint8_t rival, uint8_t district) BANKED {
    uint8_t y;
    VBK_REG = 1;
    fill_win_rect(0, 2, 20, 6, PAL_UI);
    fill_win_rect(7, 2, 13, 1, PAL_PIT);
    fill_win_rect(7, 6, 13, 2, PAL_PIT);
    VBK_REG = 0;
    fill_win_rect(0, 2, 20, 6, 0);
    gfx_duel_face(rival);
    rival_name(rival, strbuf);
    win_text(7, 2, strbuf);
    duel_line(rival, strbuf);
    win_wrap(strbuf);
    win_text(7, 6, "DUEL! + SPEED");
    win_text(7, 7, "WIN " STR(DUEL_PAY) " CRED");
    sfx(SFX_SIREN);
    for (y = HUD_TOP; y > PANEL_TOP; y -= 6) panel_at(y - 6);
    wait_frames(100);
    for (y = PANEL_TOP; y < HUD_TOP; y += 6) panel_at(y + 6);
    gfx_road_palette(district, PAL_SLUDGE);
    sfx(SFX_GO);
}
