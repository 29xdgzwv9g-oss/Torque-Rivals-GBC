/* Turns an ASCII track into metatiles, and streams it into the 32x32 background map. */
#pragma bank 255

#include "common.h"
#include "gfx.h"
#include "track.h"

uint8_t  wp_count;
uint16_t wp_x[MAX_WPS], wp_y[MAX_WPS];
uint16_t grid_x[GRID_SLOTS], grid_y[GRID_SLOTS];
uint8_t  pickup_count;
uint16_t pickup_x[MAX_PICKUPS], pickup_y[MAX_PICKUPS];

static uint8_t cam_tx, cam_ty;
static uint8_t col_buf[32], attr_buf[32];

/* Background palette for each metatile id */
static const uint8_t mt_pal[16] = {
    PAL_ROAD, PAL_ROAD, PAL_WALL, PAL_WALL, PAL_NEON, PAL_NEON, PAL_SLUDGE, PAL_HAZARD,
    PAL_FINISH, PAL_SLUDGE, PAL_ROAD, PAL_ROAD, PAL_HAZARD, PAL_NEON, PAL_SLUDGE, PAL_ROAD
};

void track_name(uint8_t idx, char *out) BANKED {
    if (idx < 5) track_name_a(idx, out);
    else track_name_b(idx - 5, out);
}

static uint8_t parse_cell(uint8_t c, uint8_t x, uint8_t y) {
    uint16_t px = (uint16_t)x * 16 + 8, py = (uint16_t)y * 16 + 8;
    if (c >= 'a' && c <= 'z') {
        c -= 'a';
        wp_x[c] = px;
        wp_y[c] = py;
        if (c + 1 > wp_count) wp_count = c + 1;
        return c == 0 ? MT_FINISH : MT_ROAD;
    }
    if (c >= '1' && c <= '5') {
        c -= '1';
        grid_x[c] = px;
        grid_y[c] = py;
        return MT_ROAD;
    }
    switch (c) {
    case '#': return ((x * 7 + y * 3) & 3) ? MT_ROOF : MT_WINDOWS;
    case '%': return MT_BARRIER;
    case 'W': return MT_WATER;
    case '$': return MT_SIGN;
    case 'T': return MT_PLANTER;
    case '=': return MT_BOOST;
    case '~': return MT_SLUDGE;
    case '!': return MT_HAZARD;
    case ':': return MT_ROUGH;
    case '_': return MT_FINISH;
    case '+':
        if (pickup_count < MAX_PICKUPS) {
            pickup_x[pickup_count] = px;
            pickup_y[pickup_count] = py;
            pickup_count++;
        }
        return MT_CRATE;
    case '.':
        if (((x * 5 + y * 11) % 23) == 0) return MT_MANHOLE;
        if (((x * 3 + y * 7) % 17) == 0) return MT_STUD;
        return MT_ROAD;
    }
    return MT_ROOF;
}

void track_load(uint8_t idx) BANKED {
    uint8_t x, y;
    uint8_t *p;
    if (idx < 5) track_copy_a(idx);
    else track_copy_b(idx - 5);
    wp_count = 0;
    pickup_count = 0;
    p = track_map;
    for (y = 0; y < track_h; y++) {
        track_row[y] = (uint16_t)y * track_w;
        for (x = 0; x < track_w; x++) {
            *p = parse_cell(*p, x, y);
            p++;
        }
    }
}

static void cell_tile(uint8_t tx, uint8_t ty, uint8_t *tile, uint8_t *attr) {
    uint8_t mx = tx >> 1, my = ty >> 1, mt;
    if (mx >= track_w || my >= track_h) mt = MT_WATER;
    else mt = track_map[track_row[my] + mx];
    /* tiles are stored top-left, bottom-left, top-right, bottom-right */
    *tile = TRACK_BASE + (mt << 2) + ((tx & 1) << 1) + (ty & 1);
    *attr = mt_pal[mt];
}

static void draw_column(uint8_t tx) {
    uint8_t r, ty;
    for (r = 0; r < 32; r++) {
        ty = cam_ty + ((uint8_t)(r - cam_ty) & 31);
        cell_tile(tx, ty, &col_buf[r], &attr_buf[r]);
    }
    VBK_REG = 1;
    set_bkg_tiles(tx & 31, 0, 1, 32, attr_buf);
    VBK_REG = 0;
    set_bkg_tiles(tx & 31, 0, 1, 32, col_buf);
}

static void draw_row(uint8_t ty) {
    uint8_t c, tx;
    for (c = 0; c < 32; c++) {
        tx = cam_tx + ((uint8_t)(c - cam_tx) & 31);
        cell_tile(tx, ty, &col_buf[c], &attr_buf[c]);
    }
    VBK_REG = 1;
    set_bkg_tiles(0, ty & 31, 32, 1, attr_buf);
    VBK_REG = 0;
    set_bkg_tiles(0, ty & 31, 32, 1, col_buf);
}

void track_draw_all(uint16_t camx, uint16_t camy) BANKED {
    uint8_t k;
    cam_tx = camx >> 3;
    cam_ty = camy >> 3;
    for (k = 0; k < 32; k++) draw_column(cam_tx + k);
}

void track_scroll(uint16_t camx, uint16_t camy) BANKED {
    uint8_t ntx = camx >> 3, nty = camy >> 3;
    if (ntx != cam_tx) {
        if (ntx == cam_tx + 1) { cam_tx = ntx; draw_column(cam_tx + 21); }
        else if (ntx + 1 == cam_tx) { cam_tx = ntx; draw_column(cam_tx); }
        else { track_draw_all(camx, camy); return; }
    }
    if (nty != cam_ty) {
        if (nty == cam_ty + 1) { cam_ty = nty; draw_row(cam_ty + 17); }
        else if (nty + 1 == cam_ty) { cam_ty = nty; draw_row(cam_ty); }
        else track_draw_all(camx, camy);
    }
}
