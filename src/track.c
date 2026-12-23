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
static const uint8_t mt_pal[24] = {
    PAL_ROAD, PAL_ROAD, PAL_ROAD, PAL_WALL, PAL_WALL, PAL_WALL, PAL_WALL, PAL_WALL,
    PAL_NEON, PAL_SLUDGE, PAL_WALL, PAL_WALL, PAL_WALL, PAL_WALL, PAL_WALL, PAL_WALL,
    PAL_NEON, PAL_NEON, PAL_SLUDGE, PAL_HAZARD, PAL_FINISH, PAL_SLUDGE, PAL_ROAD, PAL_PIT
};

/* Buildings: mostly 32x32 towers, with a few small roofs between them. */
static uint8_t building(uint8_t x, uint8_t y) {
    uint8_t block = ((x >> 1) * 3 + (y >> 1) * 5) & 7;
    if (block >= 6) return ((x ^ y) & 1) ? MT_ROOF : MT_VENT;
    return (block < 3 ? MT_TOWER_A : MT_TOWER_B) + (x & 1) + ((y & 1) << 3);
}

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
    case '#': return building(x, y);
    case '%': return MT_BARRIER;
    case 'W': return MT_WATER;
    case '$': return MT_SIGN;
    case 'T': return MT_PLANTER;
    case '=': return MT_BOOST;
    case '~': return MT_SLUDGE;
    case '!': return MT_HAZARD;
    case ':': return MT_ROUGH;
    case 'P': return MT_PIT;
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
        if (((x * 3 + y * 7) % 17) == 0) return MT_MARKING;
        return MT_ROAD;
    }
    return building(x, y);
}

/* Drive the same map the other way: keep the finish, reverse the gates, and
   mirror the grid across the line. Boost pads work in any direction. */
static void reverse_track(void) {
    uint8_t i = 1, j = wp_count - 1;
    uint16_t t;
    while (i < j) {
        t = wp_x[i]; wp_x[i] = wp_x[j]; wp_x[j] = t;
        t = wp_y[i]; wp_y[i] = wp_y[j]; wp_y[j] = t;
        i++; j--;
    }
    for (i = 0; i < GRID_SLOTS; i++) {
        grid_x[i] = wp_x[0] * 2 - grid_x[i];
        grid_y[i] = wp_y[0] * 2 - grid_y[i];
    }
    track_angle += 128;
}

/* LIVE WIRES: one shock tile beside the racing line on every other stretch.
   The road is five cells wide, so there is always a clean way past. */
static void add_traps(void) {
    uint8_t i, j, x, y, *p;
    for (i = 1; i < wp_count; i += 2) {
        j = i + 1 < wp_count ? i + 1 : 0;
        x = (wp_x[i] + wp_x[j]) >> 5;
        y = (wp_y[i] + wp_y[j]) >> 5;
        if (wp_x[i] == wp_x[j]) x += rng() & 1 ? 1 : -1;
        else y += rng() & 1 ? 1 : -1;
        p = &track_map[track_row[y] + x];
        if (*p == MT_ROAD || *p == MT_MANHOLE || *p == MT_MARKING) *p = MT_HAZARD;
    }
}

void track_load(uint8_t track, uint8_t traps) BANKED {
    uint8_t x, y, idx = TRACK_ID(track);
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
    if (track & TRACK_REVERSE) reverse_track();
    if (traps) add_traps();
}

/* Stream only the visible span (plus the partial edge tile). Expand
   adjacent tile pairs from one metatile, rotated into the 32-tile ring.
   The unused tail of each uploaded strip is outside the viewport. */
static void draw_column(uint8_t tx) {
    uint8_t base = TRACK_BASE + ((tx & 1) << 1);
    uint8_t y = cam_ty >> 1, pos = cam_ty & 30, n = 9;
    uint8_t mx = tx >> 1, mt;
    do {
        mt = (mx < track_w && y < track_h) ? track_map[track_row[y] + mx] : MT_WATER;
        attr_buf[pos] = attr_buf[pos + 1] = mt_pal[mt];
        col_buf[pos] = base + (mt << 2);
        col_buf[pos + 1] = col_buf[pos] + 1;
        pos = (pos + 2) & 31;
        y++;
    } while (--n);
    VBK_REG = 1;
    set_bkg_tiles(tx & 31, 0, 1, 32, attr_buf);
    VBK_REG = 0;
    set_bkg_tiles(tx & 31, 0, 1, 32, col_buf);
}

static void draw_row(uint8_t ty) {
    uint8_t base = TRACK_BASE + (ty & 1);
    uint8_t x = cam_tx >> 1, pos = cam_tx & 30, n = 11;
    uint8_t my = ty >> 1, mt;
    do {
        mt = (my < track_h && x < track_w) ? track_map[track_row[my] + x] : MT_WATER;
        attr_buf[pos] = attr_buf[pos + 1] = mt_pal[mt];
        col_buf[pos] = base + (mt << 2);
        col_buf[pos + 1] = col_buf[pos] + 2;
        pos = (pos + 2) & 31;
        x++;
    } while (--n);
    VBK_REG = 1;
    set_bkg_tiles(0, ty & 31, 32, 1, attr_buf);
    VBK_REG = 0;
    set_bkg_tiles(0, ty & 31, 32, 1, col_buf);
}

void track_draw_all(uint16_t camx, uint16_t camy) BANKED {
    uint8_t k;
    cam_tx = camx >> 3;
    cam_ty = camy >> 3;
    for (k = 0; k < 21; k++) draw_column(cam_tx + k);
}

void track_scroll(uint16_t camx, uint16_t camy) BANKED {
    uint8_t ntx = camx >> 3, nty = camy >> 3;
    if (ntx != cam_tx) {
        if (ntx == cam_tx + 1) { cam_tx = ntx; draw_column(cam_tx + 20); }
        else if (ntx + 1 == cam_tx) { cam_tx = ntx; draw_column(cam_tx); }
        else { track_draw_all(camx, camy); return; }
    }
    if (nty != cam_ty) {
        if (nty == cam_ty + 1) { cam_ty = nty; draw_row(cam_ty + 16); }
        else if (nty + 1 == cam_ty) { cam_ty = nty; draw_row(cam_ty); }
        else track_draw_all(camx, camy);
    }
}
