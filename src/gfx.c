/* Loads tiles and sets Game Boy Color palettes. All colors live here. */
#pragma bank 255

#include "common.h"
#include "gfx.h"
#include "font.h"
#include "ui.h"
#include "sprites.h"
#include "tracktiles.h"
#include "title.h"
#include "portrait_kaito.h"
#include "portrait_rin.h"
#include "portrait_tetsu.h"
#include "portrait_hex.h"
#include "portrait_static.h"
#include "portrait_zero.h"
#include "portrait_mama.h"
#include "portrait_sato.h"
#include "portrait_echo.h"

/* Menu background palettes. Index 0 = background, 1 = text shadow, 2 = accent, 3 = text. */
static const palette_color_t menu_pals[] = {
    RGB8(8, 8, 28),  RGB8(40, 40, 90),  RGB8(0, 220, 255),  RGB8(255, 255, 255), /* 0 normal */
    RGB8(0, 0, 0),   RGB8(110, 0, 120), RGB8(255, 40, 160), RGB8(190, 255, 255), /* 1 title logo */
    RGB8(8, 8, 28),  RGB8(60, 40, 0),   RGB8(255, 160, 0),  RGB8(255, 235, 40),  /* 2 selected (yellow) */
    RGB8(8, 8, 28),  RGB8(60, 0, 50),   RGB8(255, 60, 200), RGB8(255, 110, 220), /* 3 pink */
    RGB8(8, 8, 28),  RGB8(0, 50, 20),   RGB8(40, 200, 90),  RGB8(90, 255, 130),  /* 4 green */
    RGB8(8, 8, 28),  RGB8(60, 0, 0),    RGB8(255, 60, 40),  RGB8(255, 90, 80),   /* 5 red */
    RGB8(8, 8, 28),  RGB8(20, 20, 40),  RGB8(80, 80, 100),  RGB8(120, 120, 145), /* 6 gray */
};

/* Race palettes, one block per district: road, wall, neon, hazard, sludge, finish. */
static const palette_color_t district_pals[5][24] = {
    { /* Neon Docks */
        RGB8(10, 10, 20), RGB8(40, 44, 60),  RGB8(70, 76, 96),   RGB8(220, 220, 240),
        RGB8(5, 5, 15),   RGB8(30, 20, 60),  RGB8(70, 40, 120),  RGB8(0, 255, 230),
        RGB8(10, 0, 20),  RGB8(60, 0, 80),   RGB8(255, 60, 200), RGB8(255, 220, 255),
        RGB8(0, 10, 30),  RGB8(0, 60, 120),  RGB8(60, 160, 255), RGB8(220, 255, 255),
        RGB8(10, 20, 10), RGB8(40, 80, 30),  RGB8(90, 160, 60),  RGB8(200, 255, 120),
        RGB8(0, 0, 0),    RGB8(80, 80, 80),  RGB8(160, 160, 160),RGB8(255, 255, 255),
    },
    { /* Kabuki Row */
        RGB8(16, 8, 8),   RGB8(52, 38, 40),  RGB8(84, 64, 66),   RGB8(255, 220, 180),
        RGB8(15, 5, 5),   RGB8(70, 20, 20),  RGB8(140, 40, 30),  RGB8(255, 200, 60),
        RGB8(20, 0, 0),   RGB8(120, 0, 20),  RGB8(255, 60, 40),  RGB8(255, 230, 120),
        RGB8(10, 0, 30),  RGB8(60, 20, 120), RGB8(150, 90, 255), RGB8(240, 220, 255),
        RGB8(20, 10, 0),  RGB8(80, 50, 10),  RGB8(150, 100, 20), RGB8(255, 200, 80),
        RGB8(0, 0, 0),    RGB8(90, 70, 60),  RGB8(170, 150, 140),RGB8(255, 245, 230),
    },
    { /* Skyline Arcology */
        RGB8(20, 24, 40), RGB8(70, 80, 110), RGB8(110, 120, 150),RGB8(240, 250, 255),
        RGB8(10, 15, 40), RGB8(50, 70, 130), RGB8(100, 130, 200),RGB8(255, 255, 255),
        RGB8(0, 10, 40),  RGB8(0, 80, 160),  RGB8(0, 200, 255),  RGB8(220, 255, 255),
        RGB8(20, 0, 30),  RGB8(80, 0, 120),  RGB8(200, 80, 255), RGB8(255, 220, 255),
        RGB8(10, 30, 20), RGB8(30, 90, 60),  RGB8(60, 160, 100), RGB8(180, 255, 200),
        RGB8(0, 0, 0),    RGB8(80, 90, 110), RGB8(170, 180, 200),RGB8(255, 255, 255),
    },
    { /* The Undersink */
        RGB8(10, 12, 8),  RGB8(40, 46, 34),  RGB8(70, 80, 60),   RGB8(200, 220, 170),
        RGB8(10, 10, 5),  RGB8(50, 45, 30),  RGB8(90, 80, 50),   RGB8(255, 160, 0),
        RGB8(10, 20, 0),  RGB8(40, 90, 0),   RGB8(160, 255, 0),  RGB8(240, 255, 200),
        RGB8(30, 0, 0),   RGB8(120, 20, 0),  RGB8(255, 90, 0),   RGB8(255, 240, 160),
        RGB8(0, 20, 5),   RGB8(20, 90, 20),  RGB8(60, 200, 40),  RGB8(200, 255, 150),
        RGB8(0, 0, 0),    RGB8(70, 80, 60),  RGB8(150, 160, 130),RGB8(240, 255, 220),
    },
    { /* Zero Point */
        RGB8(12, 4, 20),  RGB8(45, 30, 70),  RGB8(80, 60, 110),  RGB8(240, 220, 255),
        RGB8(8, 0, 16),   RGB8(50, 0, 70),   RGB8(110, 20, 150), RGB8(255, 80, 255),
        RGB8(20, 0, 30),  RGB8(100, 0, 140), RGB8(255, 0, 255),  RGB8(255, 255, 255),
        RGB8(0, 0, 20),   RGB8(0, 40, 120),  RGB8(0, 160, 255),  RGB8(255, 255, 255),
        RGB8(20, 0, 10),  RGB8(90, 0, 40),   RGB8(200, 30, 90),  RGB8(255, 170, 200),
        RGB8(0, 0, 0),    RGB8(90, 60, 110), RGB8(180, 150, 210),RGB8(255, 255, 255),
    },
};

/* Car body colors: outline, body, highlight. Index 0 of every sprite palette is transparent. */
static const palette_color_t car_colors[][4] = {
    { 0, RGB8(30, 10, 10),  RGB8(225, 40, 40),   RGB8(255, 230, 160) }, /* 0 Kaito */
    { 0, RGB8(10, 20, 40),  RGB8(0, 200, 255),   RGB8(230, 255, 255) }, /* 1 Rin */
    { 0, RGB8(40, 25, 0),   RGB8(255, 190, 0),   RGB8(255, 255, 210) }, /* 2 Tetsu */
    { 0, RGB8(30, 0, 30),   RGB8(220, 40, 220),  RGB8(255, 220, 255) }, /* 3 Hex */
    { 0, RGB8(0, 25, 0),    RGB8(40, 200, 60),   RGB8(220, 255, 200) }, /* 4 Viper */
    { 0, RGB8(40, 15, 0),   RGB8(255, 120, 20),  RGB8(255, 240, 200) }, /* 5 Nova */
    { 0, RGB8(15, 15, 25),  RGB8(150, 150, 170), RGB8(255, 255, 255) }, /* 6 Razor */
    { 0, RGB8(20, 0, 40),   RGB8(130, 60, 255),  RGB8(230, 210, 255) }, /* 7 Jinx */
    { 0, RGB8(0, 0, 0),     RGB8(60, 60, 70),    RGB8(255, 40, 40)   }, /* 8 Kage */
    { 0, RGB8(0, 0, 40),    RGB8(40, 90, 255),   RGB8(200, 220, 255) }, /* 9 Blitz */
    { 0, RGB8(30, 0, 30),   RGB8(240, 240, 250), RGB8(255, 60, 160)  }, /* 10 Zero */
    { 0, RGB8(0, 0, 25),    RGB8(30, 45, 100),   RGB8(255, 50, 50)   }, /* 11 Enforcer */
};

static const palette_color_t fx_pals[] = {
    0, RGB8(60, 0, 0),   RGB8(255, 130, 0),  RGB8(255, 255, 120), /* explosions, shots */
    0, RGB8(0, 30, 60),  RGB8(0, 190, 255),  RGB8(255, 255, 255), /* pickups, EMP */
    0, RGB8(15, 10, 20), RGB8(70, 60, 85),   RGB8(255, 70, 70),   /* mines, oil */
};

/* Portraits: background, outline, hair, skin. */
static const palette_color_t portrait_pals[NUM_PORTRAITS][4] = {
    { RGB8(20, 10, 45), RGB8(30, 20, 35), RGB8(225, 40, 40),   RGB8(255, 220, 190) }, /* Kaito */
    { RGB8(0, 22, 45),  RGB8(20, 30, 55), RGB8(0, 200, 255),   RGB8(255, 225, 200) }, /* Rin */
    { RGB8(35, 22, 0),  RGB8(45, 28, 15), RGB8(255, 190, 0),   RGB8(230, 180, 140) }, /* Tetsu */
    { RGB8(28, 0, 35),  RGB8(35, 10, 45), RGB8(220, 40, 220),  RGB8(250, 220, 230) }, /* Hex */
    { RGB8(10, 12, 10), RGB8(40, 45, 50), RGB8(120, 255, 120), RGB8(220, 200, 180) }, /* Static */
    { RGB8(35, 0, 25),  RGB8(25, 10, 35), RGB8(240, 240, 255), RGB8(255, 230, 220) }, /* Zero */
    { RGB8(35, 5, 5),   RGB8(55, 20, 20), RGB8(255, 90, 40),   RGB8(220, 170, 130) }, /* Mama Kuro */
    { RGB8(5, 10, 35),  RGB8(20, 25, 45), RGB8(90, 100, 125),  RGB8(240, 215, 190) }, /* Director Sato */
    { RGB8(0, 28, 28),  RGB8(10, 45, 45), RGB8(0, 255, 200),   RGB8(230, 210, 190) }, /* Echo */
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
    set_sprite_palette(SPAL_ENFORCER, 1, car_colors[11]);
    set_sprite_palette(SPAL_FX, 3, fx_pals);
}

void gfx_portrait(uint8_t id, uint8_t x, uint8_t y) BANKED {
    uint8_t map[36], i;
    switch (id) {
    case P_KAITO:  load_tiles_banked(BANK(portrait_kaito),  portrait_kaito_tiles,  PORTRAIT_BASE, 36); break;
    case P_RIN:    load_tiles_banked(BANK(portrait_rin),    portrait_rin_tiles,    PORTRAIT_BASE, 36); break;
    case P_TETSU:  load_tiles_banked(BANK(portrait_tetsu),  portrait_tetsu_tiles,  PORTRAIT_BASE, 36); break;
    case P_HEX:    load_tiles_banked(BANK(portrait_hex),    portrait_hex_tiles,    PORTRAIT_BASE, 36); break;
    case P_STATIC: load_tiles_banked(BANK(portrait_static), portrait_static_tiles, PORTRAIT_BASE, 36); break;
    case P_ZERO:   load_tiles_banked(BANK(portrait_zero),   portrait_zero_tiles,   PORTRAIT_BASE, 36); break;
    case P_MAMA:   load_tiles_banked(BANK(portrait_mama),   portrait_mama_tiles,   PORTRAIT_BASE, 36); break;
    case P_SATO:   load_tiles_banked(BANK(portrait_sato),   portrait_sato_tiles,   PORTRAIT_BASE, 36); break;
    default:       load_tiles_banked(BANK(portrait_echo),   portrait_echo_tiles,   PORTRAIT_BASE, 36); break;
    }
    for (i = 0; i < 36; i++) map[i] = PORTRAIT_BASE + i;
    set_bkg_tiles(x, y, 6, 6, map);
    attr_rect(x, y, 6, 6, PAL_PORTRAIT);
    set_bkg_palette(PAL_PORTRAIT, 1, portrait_pals[id]);
}
