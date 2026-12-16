/* Loads tiles and sets Game Boy Color palettes. All colors live here. */
#pragma bank 255

#include "common.h"
#include "gfx.h"
#include "font.h"
#include "ui.h"
#include "sprites.h"
#include "tracktiles.h"
#include "title.h"
#include "portrait_vance.h"
#include "portrait_sable.h"
#include "portrait_hex.h"
#include "portrait_static.h"
#include "portrait_zero.h"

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
#define SIGNALS NIGHT, RGB8(24,88,104), RGB8(64,208,216), ICE, \\
    NIGHT, RGB8(104,24,48), RGB8(255,72,64), RGB8(255,232,184), \\
    NIGHT, RGB8(48,88,64), RGB8(120,176,72), RGB8(216,248,128), \\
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
};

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
};

void gfx_menu_palettes(void) BANKED {
    set_bkg_palette(0, 7, menu_pals);
}

void gfx_load_common(void) BANKED {
    load_tiles_banked(BANK(font), font_tiles, FONT_BASE, 64);
    load_tiles_banked(BANK(ui), ui_tiles, UI_BASE, 16);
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

/* Blinks the neon signs and electric hazards. Call right after vblank. */
void gfx_race_anim(uint8_t district, uint8_t phase) BANKED {
    const palette_color_t *p = district_pals[district];
    uint8_t on = phase & 1;
    set_bkg_palette_entry(PAL_NEON, 2, p[8 + 2 + on]);
    set_bkg_palette_entry(PAL_NEON, 3, p[8 + 3 - on]);
    set_bkg_palette_entry(PAL_HAZARD, 2, p[12 + 2 + on]);
}

void gfx_load_race(uint8_t district) BANKED {
    load_sprite_cells(BANK(sprites), sprites_tiles, SPR_BASE, 18, 8);
    load_sprite_cells(BANK(sprites), sprites_tiles + 64 * 16 + 4 * 16, PORTRAIT_BASE, 4, 8);
    load_sprite_cells(BANK(tracktiles), tracktiles_tiles, TRACK_BASE, 16, 8);
    set_bkg_palette(0, 1, menu_pals);
    set_bkg_palette(1, 6, district_pals[district]);
    set_bkg_palette(7, 1, &menu_pals[8]);
    set_sprite_palette(SPAL_ENFORCER, 1, car_colors[8]);
    set_sprite_palette(SPAL_FX, 3, fx_pals);
}

void gfx_portrait(uint8_t id, uint8_t x, uint8_t y) BANKED {
    uint8_t map[36], i;
    switch (id) {
    case P_VANCE:  load_tiles_banked(BANK(portrait_vance), portrait_vance_tiles, PORTRAIT_BASE, 36); break;
    case P_SABLE:  load_tiles_banked(BANK(portrait_sable), portrait_sable_tiles, PORTRAIT_BASE, 36); break;
    case P_HEX:    load_tiles_banked(BANK(portrait_hex),    portrait_hex_tiles,    PORTRAIT_BASE, 36); break;
    case P_STATIC: load_tiles_banked(BANK(portrait_static), portrait_static_tiles, PORTRAIT_BASE, 36); break;
    case P_ZERO:   load_tiles_banked(BANK(portrait_zero),   portrait_zero_tiles,   PORTRAIT_BASE, 36); break;
    default: return;
    }
    for (i = 0; i < 36; i++) map[i] = PORTRAIT_BASE + i;
    set_bkg_tiles(x, y, 6, 6, map);
    attr_rect(x, y, 6, 6, PAL_PORTRAIT);
    set_bkg_palette(PAL_PORTRAIT, 1, portrait_pals[id]);
}
