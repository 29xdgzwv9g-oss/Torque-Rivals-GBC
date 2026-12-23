/* Always-loaded helpers (ROM bank 0): input, random numbers, text, VRAM loading. */
#include <string.h>
#include "common.h"
#include "gfx.h"
#include "music.h"

uint8_t joy, joy_prev, joy_pressed;
uint8_t scx_shadow, scy_shadow;
uint8_t hud_split;
uint8_t frame_count;
char strbuf[40];

uint8_t  track_map[TRACK_MAX_CELLS];
uint16_t track_row[64];
uint8_t  track_w, track_h;
uint8_t  track_laps, track_angle;

static uint16_t rng_state = 0xACE1;

/* Surface type of each metatile id, in the order of res/tracktiles.png. */
static const uint8_t mt_surface[24] = {
    SURF_ROAD,  SURF_ROAD,  SURF_ROAD,  SURF_SOLID,
    SURF_SOLID, SURF_SOLID, SURF_SOLID, SURF_SOLID,
    SURF_SOLID, SURF_SOLID, SURF_SOLID, SURF_SOLID,
    SURF_SOLID, SURF_SOLID, SURF_SOLID, SURF_SOLID,
    SURF_SOLID, SURF_BOOST, SURF_SLOW,  SURF_HAZARD,
    SURF_ROAD,  SURF_ROUGH, SURF_ROAD,  SURF_PIT
};

void input_update(void) {
    joy_prev = joy;
    joy = joypad();
    joy_pressed = joy & ~joy_prev;
}

void frame(void) {
    wait_vbl_done();
    frame_count++;
    input_update();
}

void wait_frames(uint8_t n) {
    while (n--) frame();
}

uint8_t wait_button(void) {
    for (;;) {
        frame();
        if (joy_pressed & (J_A | J_B | J_START)) return joy_pressed;
    }
}

uint8_t rng(void) {
    rng_state ^= rng_state << 7;
    rng_state ^= rng_state >> 9;
    rng_state ^= rng_state << 8;
    return (uint8_t)rng_state;
}

uint8_t rng_range(uint8_t n) {
    return (uint8_t)(((uint16_t)rng() * n) >> 8);
}

void rng_seed(uint16_t s) {
    rng_state = s ? s : 0xACE1;
}

void screen_off(void) {
    DISPLAY_OFF;
}

void screen_on(void) {
    DISPLAY_ON;
}

void hide_all_sprites(void) {
    uint8_t i;
    for (i = 0; i < 40; i++) move_sprite(i, 0, 0);
}

void cls(void) {
    HIDE_WIN;
    hud_split = 0;
    scx_shadow = scy_shadow = 0;
    SCX_REG = SCY_REG = 0;
    VBK_REG = 1;
    fill_bkg_rect(0, 0, 32, 32, 0);
    VBK_REG = 0;
    fill_bkg_rect(0, 0, 32, 32, 0);
    hide_all_sprites();
}

static uint8_t char_tile(uint8_t c) {
    if (c >= 'a' && c <= 'z') c -= 32;
    if (c < 32 || c > 95) c = 32;
    return c - 32 + FONT_BASE;
}

void print(uint8_t x, uint8_t y, const char *s) {
    uint8_t buf[32];
    uint8_t n = 0;
    while (*s && n < 32) buf[n++] = char_tile((uint8_t)*s++);
    if (n) set_bkg_tiles(x, y, n, 1, buf);
}

uint8_t num_to_str(char *out, uint16_t n) {
    char tmp[6];
    uint8_t i = 0, j = 0;
    do { tmp[i++] = '0' + (n % 10); n /= 10; } while (n);
    while (i) out[j++] = tmp[--i];
    out[j] = 0;
    return j;
}

void print_num(uint8_t x, uint8_t y, uint16_t n, uint8_t width) {
    char s[8];
    uint8_t len = num_to_str(s, n);
    while (len < width) { put_tile(x++, y, FONT_BASE); width--; }
    print(x, y, s);
}

void str_copy(char *dst, const char *src) {
    while ((*dst++ = *src++));
}

void put_tile(uint8_t x, uint8_t y, uint8_t tile) {
    set_bkg_tile_xy(x, y, tile);
}

/* Icons live in VRAM bank 1, so no other screen can overwrite them. */
void put_icon(uint8_t x, uint8_t y, uint8_t icon, uint8_t pal) {
    set_bkg_tile_xy(x, y, icon);
    attr_rect(x, y, 1, 1, pal | 0x08);
}

const char *print_wrap(uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *s) {
    uint8_t line = 0, col = 0, len, i;
    while (*s) {
        if (*s == '\n') {
            s++; line++; col = 0;
            if (line >= h) return s;
            continue;
        }
        if (*s == ' ') {
            s++;
            if (col) col++;
            continue;
        }
        len = 0;
        while (s[len] && s[len] != ' ' && s[len] != '\n') len++;
        if (col && col + len > w) {
            line++; col = 0;
            if (line >= h) return s;
        }
        for (i = 0; i < len; i++) {
            if (col >= w) {
                line++; col = 0;
                if (line >= h) return s;
            }
            set_bkg_tile_xy(x + col, y + line, char_tile((uint8_t)*s++));
            col++;
        }
    }
    return 0;
}

void fill_area(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t tile) {
    fill_bkg_rect(x, y, w, h, tile);
}

void attr_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t attr) {
    VBK_REG = 1;
    fill_bkg_rect(x, y, w, h, attr);
    VBK_REG = 0;
}

/* A blank menu page with a neon title bar. */
void title_page(const char *s) {
    uint8_t n = strlen(s), x = (20 - n) >> 1;
    screen_off();
    cls();
    gfx_menu_palettes();
    fill_area(0, 0, 20, 1, UI_NEON);
    attr_rect(0, 0, 20, 1, 3);
    print(x, 0, s);
    attr_rect(x, 0, n, 1, 2);
}

void draw_box(uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
    uint8_t x2 = x + w - 1, y2 = y + h - 1;
    fill_bkg_rect(x + 1, y, w - 2, 1, UI_HEDGE);
    fill_bkg_rect(x + 1, y2, w - 2, 1, UI_HEDGE);
    fill_bkg_rect(x, y + 1, 1, h - 2, UI_VEDGE);
    fill_bkg_rect(x2, y + 1, 1, h - 2, UI_VEDGE);
    set_bkg_tile_xy(x, y, UI_CORNER);
    set_bkg_tile_xy(x2, y, UI_CORNER);
    set_bkg_tile_xy(x, y2, UI_CORNER);
    set_bkg_tile_xy(x2, y2, UI_CORNER);
    VBK_REG = 1;
    fill_bkg_rect(x2, y + 1, 1, h - 2, S_FLIPX);
    fill_bkg_rect(x + 1, y2, w - 2, 1, S_FLIPY);
    set_bkg_tile_xy(x2, y, S_FLIPX);
    set_bkg_tile_xy(x, y2, S_FLIPY);
    set_bkg_tile_xy(x2, y2, S_FLIPX | S_FLIPY);
    VBK_REG = 0;
}

void draw_bar(uint8_t x, uint8_t y, uint8_t filled, uint8_t len) {
    uint8_t i;
    for (i = 0; i < len; i++)
        set_bkg_tile_xy(x + i, y, i < filled ? UI_BAR_FULL : UI_BAR_EMPTY);
}

void load_tiles_banked(uint8_t bank, const uint8_t *data, uint8_t first, uint8_t count) {
    uint8_t save_bank = CURRENT_BANK;
    SWITCH_ROM(bank);
    set_sprite_data(first, count, data);
    SWITCH_ROM(save_bank);
}

void copy_banked(uint8_t bank, const void *src, void *dst, uint8_t size) {
    uint8_t save_bank = CURRENT_BANK;
    SWITCH_ROM(bank);
    memcpy(dst, src, size);
    SWITCH_ROM(save_bank);
}

/* Copies 16x16 cells from a row-major tile sheet into VRAM in the order
   8x16 sprite mode wants: top-left, bottom-left, top-right, bottom-right. */
void load_sprite_cells(uint8_t bank, const uint8_t *data, uint8_t first, uint8_t cells, uint8_t cells_per_row) {
    uint8_t save_bank = CURRENT_BANK;
    uint8_t c, row, col;
    uint16_t tl, stride = (uint16_t)cells_per_row * 2;
    SWITCH_ROM(bank);
    for (c = 0; c < cells; c++) {
        row = c / cells_per_row;
        col = c % cells_per_row;
        tl = (uint16_t)row * 2 * stride + col * 2;
        set_sprite_data(first + c * 4 + 0, 1, data + tl * 16);
        set_sprite_data(first + c * 4 + 1, 1, data + (tl + stride) * 16);
        set_sprite_data(first + c * 4 + 2, 1, data + (tl + 1) * 16);
        set_sprite_data(first + c * 4 + 3, 1, data + (tl + stride + 1) * 16);
    }
    SWITCH_ROM(save_bank);
}

void load_map_banked(uint8_t bank, const uint8_t *map, uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
    uint8_t save_bank = CURRENT_BANK;
    SWITCH_ROM(bank);
    set_bkg_tiles(x, y, w, h, map);
    SWITCH_ROM(save_bank);
}

/* sin() of 32 directions scaled to 64. cos(a) = sin32[a + 8]. */
const int8_t sin32[40] = {
    0, 12, 24, 36, 45, 53, 59, 63, 64, 63, 59, 53, 45, 36, 24, 12,
    0, -12, -24, -36, -45, -53, -59, -63, -64, -63, -59, -53, -45, -36, -24, -12,
    0, 12, 24, 36, 45, 53, 59, 63
};

/* Angle (0-255, 0 = up, clockwise) from the origin toward (dx, dy). */
uint8_t angle_to(int16_t dx, int16_t dy) {
    uint16_t ax = dx < 0 ? -dx : dx;
    uint16_t ay = dy < 0 ? -dy : dy;
    uint16_t big, small, ratio;
    uint8_t o, a;
    if (ax == 0 && ay == 0) return 0;
    big = ax > ay ? ax : ay;
    small = ax > ay ? ay : ax;
    while (big > 127) { big >>= 1; small >>= 1; }
    ratio = (small << 8) / big;
    if (ratio < 25) o = 0;
    else if (ratio < 78) o = 1;
    else if (ratio < 137) o = 2;
    else if (ratio < 210) o = 3;
    else o = 4;
    if (ay >= ax) {
        if (dy < 0) a = dx >= 0 ? o : 32 - o;
        else a = dx >= 0 ? 16 - o : 16 + o;
    } else {
        if (dx >= 0) a = dy < 0 ? 8 - o : 8 + o;
        else a = dy >= 0 ? 24 - o : 24 + o;
    }
    return (a & 31) << 3;
}

uint8_t surf_at(uint16_t px, uint16_t py) {
    uint16_t tx = px >> 4, ty = py >> 4;
    if (tx >= track_w || ty >= track_h) return SURF_SOLID;
    return mt_surface[track_map[track_row[(uint8_t)ty] + (uint8_t)tx]];
}
