/* Loads tiles and sets Game Boy Color palettes. All colors live here. */
#pragma bank 255

#include "common.h"
#include "gfx.h"
#include "font.h"
#include "ui.h"
#include "icons.h"
#include "sprites.h"
#include "tracktiles.h"
#include "title.h"
#include "portrait_vance.h"
#include "portrait_sable.h"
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
#include "race.h"

/* Dark Deco: midnight ground, slate shadow, ice type and aged gold.
   Reserve mint and coral for positive and dangerous states. */
#define NIGHT RGB8(8,16,32)
#define SLATE RGB8(72,96,128)
#define ICE   RGB8(216,240,255)
#define GOLD  RGB8(232,184,88)
static const palette_color_t menu_pals[] = {
    NIGHT, RGB8(40,56,80), SLATE, ICE,
    NIGHT, SLATE, GOLD, ICE,
    NIGHT, RGB8(88,64,32), GOLD, RGB8(255,216,128),
    NIGHT, RGB8(32,48,72), SLATE, RGB8(144,192,224),
    NIGHT, RGB8(24,64,64), RGB8(64,168,144), RGB8(144,240,200),
    NIGHT, RGB8(80,24,32), RGB8(224,72,56), RGB8(255,128,104),
    NIGHT, RGB8(32,40,56), RGB8(72,80,96), RGB8(128,144,160),
};

/* District architecture varies, but boost chevrons, electric arcs,
   sludge and the finish keep the same cues across every route. */
#define ROAD NIGHT, RGB8(40,56,80), RGB8(88,112,136), ICE
#define SIGNALS NIGHT, RGB8(24,88,104), RGB8(64,208,216), ICE, \
    NIGHT, RGB8(104,24,48), RGB8(255,72,64), RGB8(255,232,184), \
    NIGHT, RGB8(48,88,64), RGB8(120,176,72), RGB8(216,248,128), \
    NIGHT, SLATE, RGB8(160,192,208), RGB8(255,255,255)
static const palette_color_t district_pals[5][24] = {
    { ROAD, NIGHT, RGB8(24,40,72), SLATE, RGB8(120,200,208), SIGNALS },
    { ROAD, NIGHT, RGB8(56,40,56), RGB8(144,80,80), GOLD, SIGNALS },
    { ROAD, NIGHT, RGB8(40,64,96), RGB8(112,144,176), ICE, SIGNALS },
    { ROAD, NIGHT, RGB8(32,48,48), RGB8(80,112,104), RGB8(200,152,88), SIGNALS },
    { ROAD, NIGHT, RGB8(40,32,64), RGB8(128,104,152), GOLD, SIGNALS },
};

/* Car body colors: outline, body, highlight. Index 0 of every sprite palette is transparent. */
static const palette_color_t car_colors[][4] = {
    { 0, NIGHT, RGB8(248,80,48), RGB8(255,224,136) }, /* Vance */
    { 0, NIGHT, RGB8(64,200,248), ICE },             /* Sable */
    { 0, NIGHT, RGB8(208,88,232), RGB8(255,216,248) }, /* Hex */
    { 0, RGB8(15, 15, 25),  RGB8(150, 150, 170), RGB8(255, 255, 255) }, /* 3 Razor */
    { 0, RGB8(20, 0, 40),   RGB8(130, 60, 255),  RGB8(230, 210, 255) }, /* 4 Jinx */
    { 0, RGB8(0, 0, 0),     RGB8(60, 60, 70),    RGB8(255, 40, 40)   }, /* 5 Kage */
    { 0, RGB8(0, 0, 40),    RGB8(40, 90, 255),   RGB8(200, 220, 255) }, /* 6 Blitz */
    { 0, RGB8(30, 0, 30),   RGB8(240, 240, 250), RGB8(255, 60, 160)  }, /* 7 Zero */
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
    0, RGB8(15, 10, 20), RGB8(70, 60, 85),   RGB8(255, 70, 70),   /* mines, oil */
};

/* Portraits: background, outline, hair, skin. */
static const palette_color_t portrait_pals[NUM_PORTRAITS][4] = {
    { SLATE, NIGHT, RGB8(200,72,48), RGB8(255,208,152) }, /* Vance */
    { SLATE, NIGHT, GOLD, ICE },                           /* Sable */
    { SLATE, NIGHT, RGB8(208,104,216), ICE },              /* Hex */
    { SLATE, NIGHT, RGB8(88,200,176), RGB8(240,200,160) }, /* Static */
    { SLATE, NIGHT, ICE, GOLD },                           /* Zero */
    { SLATE, NIGHT, RGB8(200,48,56), RGB8(224,176,136) },  /* Razor */
    { SLATE, NIGHT, RGB8(152,88,255), RGB8(255,216,184) }, /* Jinx */
    { SLATE, NIGHT, RGB8(72,72,88), RGB8(208,192,184) },   /* Kage */
    { SLATE, NIGHT, RGB8(48,104,255), RGB8(240,192,144) }, /* Blitz */
};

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
    load_tiles_banked(BANK(title), title_tiles, TITLE_BASE, title_TILE_COUNT);
    load_map_banked(BANK(title), title_map, 0, 1, title_WIDTH / 8, title_HEIGHT / 8);
    attr_rect(0, 1, title_WIDTH / 8, title_HEIGHT / 8, PAL_TITLE);
}

void gfx_car_palette(uint8_t slot, uint8_t colors) BANKED {
    set_sprite_palette(slot, 1, car_colors[colors]);
}

/* Rain cools and darkens the street, so you can see the twist at a glance. */
static palette_color_t weather(palette_color_t c) {
    uint8_t r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
    if (run.twist[run.race] != TW_RAIN) return c;
    r = (r >> 1) + (r >> 3);
    g = (g >> 1) + (g >> 2);
    return r | ((uint16_t)g << 5) | ((uint16_t)b << 10);
}

/* Blinks the neon signs, electric hazards and the Enforcer's light bar.
   Call right after vblank. */
void gfx_race_anim(uint8_t district, uint8_t phase, uint8_t siren) BANKED {
    const palette_color_t *p = district_pals[district];
    uint8_t on = phase & 1;
    set_bkg_palette_entry(PAL_NEON, 2, weather(p[8 + 2 + on]));
    set_bkg_palette_entry(PAL_NEON, 3, weather(p[8 + 3 - on]));
    set_bkg_palette_entry(PAL_HAZARD, 2, p[12 + 2 + on]);
    set_sprite_palette_entry(SPAL_ENFORCER, 2, siren && on ? RGB8(255,32,32) :
                             siren ? RGB8(64,96,255) : car_colors[8][2]);
    set_sprite_palette_entry(SPAL_ENFORCER, 3, siren ? RGB8(255,255,255) : car_colors[8][3]);
}

void gfx_load_race(uint8_t district) BANKED {
    uint8_t i, j;
    palette_color_t pal[4];
    load_sprite_cells(BANK(sprites), sprites_tiles, SPR_BASE, 18, 8);
    load_sprite_cells(BANK(sprites), sprites_tiles + 64 * 16 + 4 * 16, PORTRAIT_BASE, 4, 8);
    load_sprite_cells(BANK(tracktiles), tracktiles_tiles, TRACK_BASE, 16, 8);
    set_bkg_palette(0, 1, menu_pals);
    for (i = 0; i < 6; i++) {
        for (j = 0; j < 4; j++) pal[j] = weather(district_pals[district][i * 4 + j]);
        set_bkg_palette(1 + i, 1, pal);
    }
    set_bkg_palette(7, 1, &menu_pals[8]);
    set_sprite_palette(SPAL_ENFORCER, 1, car_colors[8]);
    set_sprite_palette(SPAL_FX, 3, fx_pals);
}

/* The garage turntable: one car, any of 16 directions, two sprites. */
void gfx_load_cars(void) BANKED {
    load_sprite_cells(BANK(sprites), sprites_tiles, SPR_BASE, 10, 8);
}

void gfx_car_show(uint8_t ride, uint8_t x, uint8_t y, uint8_t dir) BANKED {
    uint8_t f, prop = 0, base, k = 0;
    dir &= 15;
    if (dir <= 4) f = dir;
    else if (dir <= 8) { f = 8 - dir; prop = S_FLIPY; }
    else if (dir < 12) { f = dir - 8; prop = S_FLIPX | S_FLIPY; }
    else { f = 16 - dir; prop = S_FLIPX; }
    base = CELL_TILE((ride == RIDE_BRUTE ? CELL_ENFORCER : CELL_CAR) + f);
    if (prop & S_FLIPX) k = 2;
    set_sprite_tile(0, base + k);
    set_sprite_tile(1, base + 2 - k);
    set_sprite_prop(0, prop);
    set_sprite_prop(1, prop);
    move_sprite(0, x + 8, y + 16);
    move_sprite(1, x + 16, y + 16);
}

static void load_face(uint8_t id, uint8_t tile) {
    switch (id) {
    case P_VANCE:  load_tiles_banked(BANK(portrait_vance),  portrait_vance_tiles,  tile, 36); break;
    case P_SABLE:  load_tiles_banked(BANK(portrait_sable),  portrait_sable_tiles,  tile, 36); break;
    case P_HEX:    load_tiles_banked(BANK(portrait_hex),    portrait_hex_tiles,    tile, 36); break;
    case P_STATIC: load_tiles_banked(BANK(portrait_static), portrait_static_tiles, tile, 36); break;
    case P_RAZOR:  load_tiles_banked(BANK(portrait_razor),  portrait_razor_tiles,  tile, 36); break;
    case P_JINX:   load_tiles_banked(BANK(portrait_jinx),   portrait_jinx_tiles,   tile, 36); break;
    case P_KAGE:   load_tiles_banked(BANK(portrait_kage),   portrait_kage_tiles,   tile, 36); break;
    case P_BLITZ:  load_tiles_banked(BANK(portrait_blitz),  portrait_blitz_tiles,  tile, 36); break;
    default:       load_tiles_banked(BANK(portrait_zero),   portrait_zero_tiles,   tile, 36); break;
    }
}

static void portrait(uint8_t id, uint8_t x, uint8_t y, uint8_t tile, uint8_t pal) {
    uint8_t map[36], i;
    load_face(id, tile);
    for (i = 0; i < 36; i++) map[i] = tile + i;
    set_bkg_tiles(x, y, 6, 6, map);
    attr_rect(x, y, 6, 6, pal);
    set_bkg_palette(pal, 1, portrait_pals[id]);
}

void gfx_portrait(uint8_t id, uint8_t x, uint8_t y) BANKED {
    portrait(id, x, y, PORTRAIT_BASE, PAL_PORTRAIT);
}

/* Second face, for the one scene that needs two. Borrows the car tiles. */
void gfx_portrait_two(uint8_t id, uint8_t x, uint8_t y) BANKED {
    portrait(id, x, y, SPR_BASE, PAL_PORTRAIT2);
}

/* ---------------------------------------------------------------- track screen */
/* The top four rows of a backdrop, under the name, then the bottom three. */
static const palette_color_t backdrop_pals[NUM_TRACKS][8] = {
    { NIGHT, RGB8(24,64,104), SLATE, ICE,
      NIGHT, RGB8(32,72,112), RGB8(96,168,200), RGB8(255,176,88) }, /* harbor_loop */
    { NIGHT, RGB8(96,48,40), RGB8(160,96,72), RGB8(255,224,168),
      RGB8(24,16,32), RGB8(72,40,56), RGB8(208,96,56), RGB8(64,160,168) }, /* container_maze */
    { RGB8(24,8,32), RGB8(88,24,72), RGB8(160,64,96), RGB8(255,232,184),
      RGB8(24,8,32), RGB8(72,32,56), RGB8(232,64,48), RGB8(255,216,112) }, /* lantern_alley */
    { RGB8(32,8,24), RGB8(144,40,48), RGB8(216,96,64), RGB8(255,240,200),
      RGB8(32,8,24), RGB8(72,24,48), RGB8(232,48,40), RGB8(152,120,136) }, /* red_gate_run */
    { RGB8(8,24,32), RGB8(16,80,80), RGB8(64,144,136), RGB8(216,255,232),
      RGB8(8,24,32), RGB8(32,72,72), RGB8(72,184,136), RGB8(200,255,176) }, /* arcology_ring */
    { RGB8(16,8,48), RGB8(56,40,128), RGB8(120,96,200), RGB8(232,240,255),
      RGB8(16,8,48), RGB8(56,56,120), RGB8(80,176,232), RGB8(255,128,216) }, /* glass_highway */
    { RGB8(16,24,8), RGB8(56,80,24), RGB8(112,136,48), RGB8(240,255,184),
      RGB8(16,24,8), RGB8(56,72,40), RGB8(120,168,40), RGB8(208,240,80) }, /* sludge_works */
    { RGB8(32,16,8), RGB8(112,56,24), RGB8(176,96,40), RGB8(255,232,192),
      RGB8(32,16,8), RGB8(96,56,40), RGB8(184,96,48), RGB8(240,168,80) }, /* rust_spiral */
    { RGB8(8,0,16), RGB8(72,8,48), RGB8(144,32,88), RGB8(255,255,255),
      RGB8(8,0,16), RGB8(56,24,64), RGB8(168,48,112), RGB8(255,88,168) }, /* zero_point */
};

#define BACKDROP(name) load_tiles_banked(BANK(backdrop_##name), backdrop_##name##_tiles, BACKDROP_TILE, 140)

void gfx_backdrop(uint8_t track) BANKED {
    uint8_t row[20], i, y, tile = BACKDROP_TILE;
    VBK_REG = 1;
    switch (track) {
    case 0:  BACKDROP(harbor_loop); break;
    case 1:  BACKDROP(container_maze); break;
    case 2:  BACKDROP(lantern_alley); break;
    case 3:  BACKDROP(red_gate_run); break;
    case 4:  BACKDROP(arcology_ring); break;
    case 5:  BACKDROP(glass_highway); break;
    case 6:  BACKDROP(sludge_works); break;
    case 7:  BACKDROP(rust_spiral); break;
    default: BACKDROP(zero_point); break;
    }
    VBK_REG = 0;
    for (y = 0; y < 7; y++) {
        for (i = 0; i < 20; i++) row[i] = tile++;
        set_bkg_tiles(0, y, 20, 1, row);
    }
    attr_rect(0, 0, 20, 4, 0x08 | PAL_PORTRAIT2);
    attr_rect(0, 4, 20, 3, 0x08 | PAL_PORTRAIT);
    set_bkg_palette(PAL_PORTRAIT2, 2, backdrop_pals[track]);
}

/* ---------------------------------------------------------------- rivals */
static const uint8_t rival_faces[NUM_RIVALS] = { P_SABLE, P_RAZOR, P_JINX, P_KAGE, P_BLITZ, P_ZERO };

void gfx_face(uint8_t rival, uint8_t x, uint8_t y, uint8_t slot) BANKED {
    portrait(rival_faces[rival], x, y, SPR_BASE + slot * 36, 1 + slot * 2);
}

/* Gold text and coral hearts in one palette, for a screen full of faces. */
void gfx_accent_palette(void) BANKED {
    static const palette_color_t accent[4] = { NIGHT, RGB8(88,64,32), RGB8(224,72,56), RGB8(255,216,128) };
    set_bkg_palette(PAL_PORTRAIT, 1, accent);
}

/* Rows 2 to 7 of the window, under the status bar. */
void gfx_duel_face(uint8_t rival) BANKED {
    uint8_t map[36], i, id = rival_faces[rival];
    VBK_REG = 1;
    load_face(id, BACKDROP_TILE);
    fill_win_rect(0, 2, 6, 6, 0x08 | PAL_SLUDGE);
    VBK_REG = 0;
    for (i = 0; i < 36; i++) map[i] = BACKDROP_TILE + i;
    set_win_tiles(0, 2, 6, 6, map);
    set_bkg_palette(PAL_SLUDGE, 1, portrait_pals[id]);
}

/* Gives a borrowed palette back to the road. */
void gfx_road_palette(uint8_t district, uint8_t slot) BANKED {
    uint8_t j;
    palette_color_t pal[4];
    for (j = 0; j < 4; j++) pal[j] = weather(district_pals[district][(slot - 1) * 4 + j]);
    set_bkg_palette(slot, 1, pal);
}
