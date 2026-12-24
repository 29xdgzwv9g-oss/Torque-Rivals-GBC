/* Loads tiles and sets Game Boy Color palettes. Pictures and streets bring their
   colors with them from res/; menu, car and effect colors live here. */
#pragma bank 255

#include "common.h"
#include "gfx.h"
#include "race.h"
#include "font.h"
#include "ui.h"
#include "icons.h"
#include "arms.h"
#include "sprites.h"
#include "tracktiles.h"
#include "cars.h"
#include "title.h"
#include "district_docks.h"
#include "district_kabuki.h"
#include "district_skyline.h"
#include "district_undersink.h"
#include "district_zero.h"
#include "portrait_vance.h"
#include "portrait_sable.h"
#include "portrait_sable_warm.h"
#include "portrait_hex.h"
#include "portrait_static.h"
#include "portrait_zero.h"
#include "portrait_razor.h"
#include "portrait_jinx.h"
#include "portrait_kage.h"
#include "portrait_blitz.h"
#include "backdrop_harbor_loop.h"
#include "backdrop_container_maze.h"
#include "backdrop_lantern_alley.h"
#include "backdrop_red_gate_run.h"
#include "backdrop_arcology_ring.h"
#include "backdrop_glass_highway.h"
#include "backdrop_sludge_works.h"
#include "backdrop_rust_spiral.h"
#include "backdrop_zero_point.h"
#include "ending_golden.h"
#include "ending_taillights.h"
#include "ending_ash.h"
#include "ending_throne.h"

/* Bard's brand colors, rounded to what the screen can show: blue-black #0e222d,
   light blue #4fc5d5 and aged gold #c89b44. No purple or pink.
   Reserve mint and coral for positive and dangerous states. */
#define NIGHT RGB8(16,32,48)
#define INK   RGB8(8,24,32)       /* outlines and streets, a step darker */
#define SLATE RGB8(80,128,144)
#define ICE   RGB8(208,232,240)
#define NEON  RGB8(80,200,216)
#define GOLD  RGB8(200,152,64)
#define SHINE RGB8(248,216,136)
static const palette_color_t menu_pals[] = {
    NIGHT, RGB8(40,72,88), SLATE, ICE,
    NIGHT, SLATE, GOLD, ICE,
    NIGHT, RGB8(88,64,32), GOLD, SHINE,
    NIGHT, RGB8(32,72,96), RGB8(48,136,152), NEON,
    NIGHT, RGB8(32,80,72), RGB8(80,168,136), RGB8(168,240,200),
    NIGHT, RGB8(88,24,40), RGB8(216,56,56), RGB8(255,128,104),
    NIGHT, RGB8(32,48,64), RGB8(64,88,104), RGB8(112,144,160),
};

/* Car body colors: outline, body, highlight. Index 0 of every sprite palette is transparent. */
static const palette_color_t car_colors[][4] = {
    { 0, INK, RGB8(248,80,48), RGB8(255,224,136) }, /* Vance */
    { 0, INK, RGB8(64,200,248), RGB8(216,240,255) }, /* Sable */
    { 0, INK, RGB8(96,208,168), RGB8(224,255,232) }, /* Hex */
    { 0, RGB8(15, 15, 25),  RGB8(150, 150, 170), RGB8(255, 255, 255) }, /* 3 Razor */
    { 0, RGB8(16, 40, 16),  RGB8(160, 224, 64),  RGB8(240, 255, 200) }, /* 4 Jinx */
    { 0, RGB8(0, 0, 0),     RGB8(60, 60, 70),    RGB8(255, 40, 40)   }, /* 5 Kage */
    { 0, RGB8(0, 0, 40),    RGB8(40, 90, 255),   RGB8(200, 220, 255) }, /* 6 Blitz */
    { 0, INK,               RGB8(240, 240, 240), RGB8(232, 176, 72)  }, /* 7 Zero */
    { 0, RGB8(0, 0, 25),    RGB8(30, 45, 100),   RGB8(255, 50, 50)   }, /* 8 Enforcer */
    { 0, RGB8(16,24,8),     RGB8(104,136,56),    RGB8(232,216,120)   }, /* 9 Brute */
    { 0, RGB8(40,16,0),     RGB8(255,208,40),    RGB8(255,255,232)   }, /* 10 Stiletto */
};

uint8_t ride_color(uint8_t ride) BANKED {
    static const uint8_t colors[NUM_RIDES] = { 0, 9, 10, 2 };
    return colors[ride];
}

static const palette_color_t fx_pals[] = {
    0, RGB8(60, 0, 0),   RGB8(255, 130, 0),  RGB8(255, 255, 120), /* explosions, shots */
    0, RGB8(0, 30, 60),  RGB8(0, 190, 255),  RGB8(255, 255, 255), /* pickups, EMP */
    0, INK,              RGB8(64, 80, 96),   RGB8(255, 70, 70),   /* mines, oil */
};

static void picture_palette(uint8_t slot, uint8_t bank, const palette_color_t *colors) {
    palette_color_t pal[4];
    copy_banked(bank, colors, pal, sizeof(pal));
    set_bkg_palette(slot, 1, pal);
}

void gfx_menu_palettes(void) BANKED {
    set_bkg_palette(0, 7, menu_pals);
}

void gfx_load_common(void) BANKED {
    load_tiles_banked(BANK(font), font_tiles, FONT_BASE, 64);
    load_tiles_banked(BANK(ui), ui_tiles, UI_BASE, 16);
    VBK_REG = 1;
    load_tiles_banked(BANK(icons), icons_tiles, 0, 16);
    VBK_REG = 0;
    gfx_menu_palettes();
}

void gfx_load_title(void) BANKED {
    static const uint8_t slots[4] = { 1, 4, 5, 7 };
    uint8_t i, x, row[20];
    VBK_REG = 1;
    load_tiles_banked(BANK(title), title_tiles, TITLE_BASE, title_TILE_COUNT);
    for (i = 0; i < title_HEIGHT / 8; i++) {
        copy_banked(BANK(title), title_map_attributes + i * 20, row, 20);
        for (x = 0; x < 20; x++) row[x] = slots[row[x] & 3] | 8;
        set_bkg_tiles(0, i, 20, 1, row);
    }
    VBK_REG = 0;
    load_map_banked(BANK(title), title_map, 0, 0, 20, title_HEIGHT / 8);
    for (i = 0; i < 4; i++) picture_palette(slots[i], BANK(title), title_palettes + i * 4);
}

void gfx_car_palette(uint8_t slot, uint8_t colors) BANKED {
    set_sprite_palette(slot, 1, car_colors[colors]);
}

/* Rain cools and darkens the street, so you can see the twist at a glance.
   Warm colors lose some blue as well, or red roofs would turn purple. */
static palette_color_t weather(palette_color_t c) {
    uint8_t r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
    if (run.twist[run.race] != TW_RAIN) return c;
    if (r > g) b = (b >> 1) + (b >> 2);
    r = (r >> 1) + (r >> 3);
    g = (g >> 1) + (g >> 2);
    return r | ((uint16_t)g << 5) | ((uint16_t)b << 10);
}

/* Blinks the neon signs, electric hazards and the Enforcer's light bar.
   Call right after vblank. */
void gfx_race_anim(uint8_t phase, uint8_t siren) BANKED {
    palette_color_t p[12];
    uint8_t on = phase & 1;
    copy_banked(BANK(tracktiles), tracktiles_palettes, p, sizeof(p));
    set_bkg_palette_entry(PAL_NEON, 2, weather(p[2 + on]));
    set_bkg_palette_entry(PAL_NEON, 3, weather(p[3 - on]));
    set_bkg_palette_entry(PAL_HAZARD, 2, p[8 + 2 + on]);
    set_sprite_palette_entry(SPAL_ENFORCER, 2, siren && on ? RGB8(255,32,32) :
                             siren ? RGB8(64,96,255) : car_colors[8][2]);
    set_sprite_palette_entry(SPAL_ENFORCER, 3, siren ? RGB8(255,255,255) : car_colors[8][3]);
}

static void street_palette(uint8_t slot, uint8_t bank, const palette_color_t *colors) {
    palette_color_t pal[4];
    uint8_t i;
    copy_banked(bank, colors, pal, sizeof(pal));
    for (i = 0; i < 4; i++) pal[i] = weather(pal[i]);
    set_bkg_palette(slot, 1, pal);
}

/* The district brings its road and walls. Boost, traps, sludge and the finish
   look the same on every track, so you learn them once. */
#define LOAD_DISTRICT(name) \
    load_sprite_cells(BANK(name), name##_tiles, TRACK_BASE, 16, 8); \
    street_palette(PAL_ROAD, BANK(name), name##_palettes); \
    street_palette(PAL_WALL, BANK(name), name##_palettes + 4)

void gfx_load_race(uint8_t district) BANKED {
    static const uint8_t signals[4] = { PAL_NEON, PAL_SLUDGE, PAL_HAZARD, PAL_FINISH };
    uint8_t i;
    load_sprite_cells(BANK(sprites), sprites_tiles, SPR_BASE, 8, 8);
    load_sprite_cells(BANK(sprites), sprites_tiles + 32 * 16, PORTRAIT_BASE, 4, 8);
    load_sprite_cells(BANK(tracktiles), tracktiles_tiles, (uint8_t)(TRACK_BASE + 16 * 4), 8, 8);
    set_bkg_palette(0, 1, menu_pals);
    switch (district) {
    case 0:  LOAD_DISTRICT(district_docks); break;
    case 1:  LOAD_DISTRICT(district_kabuki); break;
    case 2:  LOAD_DISTRICT(district_skyline); break;
    case 3:  LOAD_DISTRICT(district_undersink); break;
    default: LOAD_DISTRICT(district_zero); break;
    }
    for (i = 0; i < 4; i++) street_palette(signals[i], BANK(tracktiles), tracktiles_palettes + i * 4);
    set_bkg_palette(7, 1, &menu_pals[8]);
    set_sprite_palette(SPAL_ENFORCER, 1, car_colors[8]);
    set_sprite_palette(SPAL_FX, 3, fx_pals);
}

/* Five drawings of one car. Slots are the cars of a race, or the four rides. */
void gfx_load_body(uint8_t slot, uint8_t body) BANKED {
    VBK_REG = 1;
    load_sprite_cells(BANK(cars), cars_tiles + (uint16_t)body * (20 * 16), CAR_TILE(slot), 5, 5);
    VBK_REG = 0;
}

/* The garage turntable: one car, any of 16 directions, two sprites. */
void gfx_load_cars(void) BANKED {
    uint8_t i;
    for (i = 0; i < NUM_RIDES; i++) gfx_load_body(i, i);
}

void gfx_car_show(uint8_t ride, uint8_t x, uint8_t y, uint8_t dir) BANKED {
    uint8_t f, prop = 0, base, k = 0;
    dir &= 15;
    if (dir <= 4) f = dir;
    else if (dir <= 8) { f = 8 - dir; prop = S_FLIPY; }
    else if (dir < 12) { f = dir - 8; prop = S_FLIPX | S_FLIPY; }
    else { f = 16 - dir; prop = S_FLIPX; }
    base = CAR_TILE(ride) + (f << 2);
    prop |= S_BANK;
    if (prop & S_FLIPX) k = 2;
    set_sprite_tile(0, base + k);
    set_sprite_tile(1, base + 2 - k);
    set_sprite_prop(0, prop);
    set_sprite_prop(1, prop);
    move_sprite(0, x + 8, y + 16);
    move_sprite(1, x + 16, y + 16);
}

#define LOAD_FACE(name) \
    load_tiles_banked(BANK(name), name##_tiles, tile, 36); \
    copy_banked(BANK(name), name##_map_attributes, attr, 36); \
    copy_banked(BANK(name), name##_palettes, colors, sizeof(colors))

/* Each 8x8 square of a face uses one of its two palettes. */
static void portrait(uint8_t id, uint8_t x, uint8_t y, uint8_t tile, uint8_t pal, uint8_t pal2) {
    uint8_t map[36], attr[36], i;
    palette_color_t colors[8];
    switch (id) {
    case P_VANCE:      LOAD_FACE(portrait_vance); break;
    case P_SABLE:      LOAD_FACE(portrait_sable); break;
    case P_SABLE_WARM: LOAD_FACE(portrait_sable_warm); break;
    case P_HEX:        LOAD_FACE(portrait_hex); break;
    case P_STATIC:     LOAD_FACE(portrait_static); break;
    case P_RAZOR:      LOAD_FACE(portrait_razor); break;
    case P_JINX:       LOAD_FACE(portrait_jinx); break;
    case P_KAGE:       LOAD_FACE(portrait_kage); break;
    case P_BLITZ:      LOAD_FACE(portrait_blitz); break;
    default:           LOAD_FACE(portrait_zero); break;
    }
    for (i = 0; i < 36; i++) {
        map[i] = tile + i;
        attr[i] = attr[i] & 1 ? pal2 : pal;
    }
    set_bkg_palette(pal, 1, colors);
    set_bkg_palette(pal2, 1, colors + 4);
    VBK_REG = 1;
    set_bkg_tiles(x, y, 6, 6, attr);
    VBK_REG = 0;
    set_bkg_tiles(x, y, 6, 6, map);
}

void gfx_portrait(uint8_t id, uint8_t x, uint8_t y) BANKED {
    portrait(id, x, y, PORTRAIT_BASE, PAL_PORTRAIT, 1);
}

/* One letter of the font at twice the size. */
void gfx_big_char(uint8_t x, uint8_t y, uint8_t tile, char c) BANKED {
    static const uint8_t twice[16] = {
        0x00, 0x03, 0x0C, 0x0F, 0x30, 0x33, 0x3C, 0x3F, 0xC0, 0xC3, 0xCC, 0xCF, 0xF0, 0xF3, 0xFC, 0xFF
    };
    uint8_t small[16], big[64], i, row, *out;
    copy_banked(BANK(font), font_tiles + ((uint16_t)(uint8_t)(c - 32) << 4), small, 16);
    for (i = 0; i < 16; i++) {
        /* Rows are byte pairs. Four rows of the letter fill one row of tiles. */
        row = ((i & 7) >> 1 << 2) + (i & 1);
        out = big + (i & 8 ? 32 : 0) + row;
        out[0] = out[2] = twice[small[i] >> 4];
        out[16] = out[18] = twice[small[i] & 15];
    }
    set_sprite_data(tile, 4, big);
    put_tile(x, y, tile);
    put_tile(x + 1, y, tile + 1);
    put_tile(x, y + 1, tile + 2);
    put_tile(x + 1, y + 1, tile + 3);
}

/* ---------------------------------------------------------------- track screen */
#define LOAD_BACKDROP(name) \
    load_tiles_banked(BANK(name), name##_tiles, BACKDROP_TILE, 140); \
    copy_banked(BANK(name), name##_map_attributes, attr, 140); \
    copy_banked(BANK(name), name##_palettes, colors, sizeof(colors))

/* Twenty by seven squares, each with one of the picture's two palettes. */
void gfx_backdrop(uint8_t track) BANKED {
    uint8_t map[140], attr[140], i;
    palette_color_t colors[8];
    VBK_REG = 1;
    switch (track) {
    case 0:  LOAD_BACKDROP(backdrop_harbor_loop); break;
    case 1:  LOAD_BACKDROP(backdrop_container_maze); break;
    case 2:  LOAD_BACKDROP(backdrop_lantern_alley); break;
    case 3:  LOAD_BACKDROP(backdrop_red_gate_run); break;
    case 4:  LOAD_BACKDROP(backdrop_arcology_ring); break;
    case 5:  LOAD_BACKDROP(backdrop_glass_highway); break;
    case 6:  LOAD_BACKDROP(backdrop_sludge_works); break;
    case 7:  LOAD_BACKDROP(backdrop_rust_spiral); break;
    default: LOAD_BACKDROP(backdrop_zero_point); break;
    }
    for (i = 0; i < 140; i++) {
        map[i] = BACKDROP_TILE + i;
        attr[i] = 0x08 | (attr[i] & 1 ? PAL_PORTRAIT : PAL_PORTRAIT2);
    }
    set_bkg_tiles(0, 0, 20, 7, attr);
    VBK_REG = 0;
    set_bkg_tiles(0, 0, 20, 7, map);
    set_bkg_palette(PAL_PORTRAIT2, 2, colors);
}

/* ---------------------------------------------------------------- endings */
#define ENDING_ROWS 12
#define LOAD_ENDING(name) \
    load_tiles_banked(BANK(name), name##_tiles, BACKDROP_TILE, 240); \
    attrs = name##_map_attributes; \
    colors = name##_palettes; \
    bank = BANK(name)

/* A picture with six palettes. Text keeps palettes 0 and 2. */
void gfx_ending(uint8_t id) BANKED {
    static const uint8_t slots[6] = { 1, 3, 4, 5, 6, 7 };
    const unsigned char *attrs;
    const palette_color_t *colors;
    uint8_t row[20], x, y, tile = BACKDROP_TILE, bank;
    VBK_REG = 1;
    switch (id) {
    case END_GOLDEN:     LOAD_ENDING(ending_golden); break;
    case END_TAILLIGHTS: LOAD_ENDING(ending_taillights); break;
    case END_ASH:        LOAD_ENDING(ending_ash); break;
    default:             LOAD_ENDING(ending_throne); break;
    }
    for (y = 0; y < ENDING_ROWS; y++) {
        VBK_REG = 1;
        copy_banked(bank, attrs, row, 20);
        for (x = 0; x < 20; x++) row[x] = slots[row[x] & 7] | 8;
        set_bkg_tiles(0, y, 20, 1, row);
        VBK_REG = 0;
        for (x = 0; x < 20; x++) row[x] = tile++;
        set_bkg_tiles(0, y, 20, 1, row);
        attrs += 20;
    }
    for (x = 0; x < 6; x++) picture_palette(slots[x], bank, colors + x * 4);
}

/* ---------------------------------------------------------------- rivals */
void gfx_face(uint8_t rival, uint8_t x, uint8_t y, uint8_t slot) BANKED {
    static const uint8_t faces[NUM_RIVALS] = { P_SABLE, P_RAZOR, P_JINX, P_KAGE, P_BLITZ, P_ZERO };
    static const uint8_t pals[3] = { 1, 3, 5 };     /* SDCC gets 1 + slot * 2, 2 + slot * 2 wrong here */
    uint8_t pal = pals[slot];
    portrait(faces[rival], x, y, SPR_BASE + slot * 36, pal, pal + 1);
}

/* A weapon's name in narrow letters, so it fits under a face next to its icon. */
#define ARMS_TILE ((uint8_t)(SPR_BASE + 3 * 36))
#define ARM_WIDTH 5

void gfx_load_arms(void) BANKED {
    load_tiles_banked(BANK(arms), arms_tiles, ARMS_TILE, NUM_WEAPONS * ARM_WIDTH);
}

void gfx_arm(uint8_t x, uint8_t y, uint8_t weapon) BANKED {
    uint8_t i, tile = ARMS_TILE + weapon * ARM_WIDTH;
    for (i = 0; i < ARM_WIDTH; i++) put_tile(x + i, y, tile + i);
}

/* Gold text and coral hearts in one palette, for a screen full of faces. */
void gfx_accent_palette(void) BANKED {
    static const palette_color_t accent[4] = { NIGHT, RGB8(88,64,32), RGB8(216,56,56), SHINE };
    set_bkg_palette(PAL_PORTRAIT, 1, accent);
}
