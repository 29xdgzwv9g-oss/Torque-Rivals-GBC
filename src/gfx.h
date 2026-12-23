#ifndef GFX_H
#define GFX_H

#include "common.h"

/*
 * VRAM tile layout (tiles 0-255, shared by background and sprites):
 *   0-63    font (ASCII 32-95)
 *   64-79   UI tiles (res/ui.png)
 *   80-151  sprites, 18 cells of 16x16 (res/sprites.png)   -- races
 *   80-215  title logo (res/title.png)                     -- title screen
 *   152-215 track metatiles, 16 of 16x16 (res/tracktiles.png)
 *   216-231 navigation arrows (races only; reuse menu portrait tiles)
 *   216-251 portrait, 6x6 tiles (res/portraits/NAME.png)       -- menus
 *   80-119  car cells on the garage screen; 80-115 second portrait
 *   80-187  three faces on the grid screen; 80-229 the map on the track screen
 * VRAM bank 1: 0-15 icons (res/icons.png), then 16-155 the backdrop on the
 * track screen, or 16-51 the face in a last-lap duel.
 */
#define FONT_BASE      0
#define UI_BASE        64
#define SPR_BASE       80
#define TRACK_BASE     152
#define PORTRAIT_BASE  216
#define TITLE_BASE     80

#define UI_BAR_FULL    (UI_BASE + 0)
#define UI_BAR_EMPTY   (UI_BASE + 1)
#define UI_CORNER      (UI_BASE + 2)
#define UI_HEDGE       (UI_BASE + 3)
#define UI_VEDGE       (UI_BASE + 4)
#define UI_CURSOR      (UI_BASE + 5)
#define UI_HEAT        (UI_BASE + 6)
#define UI_STRIKE      (UI_BASE + 7)
#define UI_PIP_FULL    (UI_BASE + 8)
#define UI_PIP_EMPTY   (UI_BASE + 9)
#define UI_CRED        (UI_BASE + 10)
#define UI_SOLID       (UI_BASE + 11)
#define UI_HEART_EMPTY (UI_BASE + 12)
#define UI_BAR_HALF    (UI_BASE + 13)
#define UI_NEON        (UI_BASE + 14)
#define UI_HEART       (UI_BASE + 15)

/* Icons (res/icons.png), in VRAM bank 1. Weapons come first, in W_* order. */
enum { ICON_WEAPON = 0, ICON_CLASS = 6, ICON_ENGINE = 9, ICON_TIRES, ICON_AMMO, ICON_RESTOCK, ICON_RACE };

/* Sprite sheet cells (16x16). Cells marked "pair" hold two 8x16 objects. */
#define CELL_CAR       0   /* 0-4: N, NNE, NE, ENE, E */
#define CELL_ENFORCER  5   /* 5-9 */
#define CELL_BOOM1     10
#define CELL_BOOM2     11
#define CELL_OIL       12
#define CELL_MINE_CRATE 13 /* pair: mine | crate */
#define CELL_SHOTS     14  /* pair: bullet | missile */
#define CELL_RAIL_SPARK 15 /* pair: rail | spark */
#define CELL_EMP       16
#define CELL_RAIN_STAR 17  /* pair: rain streak | lucky star */
#define CELL_TILE(c)   ((uint8_t)(SPR_BASE + (c) * 4))

/* BG palette slots */
#define PAL_UI         0
#define PAL_ROAD       1
#define PAL_WALL       2
#define PAL_NEON       3
#define PAL_HAZARD     4
#define PAL_SLUDGE     5
#define PAL_FINISH     6
#define PAL_PIT        7
#define PAL_PORTRAIT   7
#define PAL_PORTRAIT2  6      /* second face in the last scene */
#define PAL_TITLE      1

/* Sprite palette slots */
#define SPAL_PLAYER    0
#define SPAL_ENFORCER  4
#define SPAL_FX        5
#define SPAL_PICKUP    6
#define SPAL_DROP      7

void gfx_load_common(void) BANKED;
void gfx_load_race(uint8_t district) BANKED;
void gfx_race_anim(uint8_t district, uint8_t phase, uint8_t siren) BANKED;
void gfx_load_title(void) BANKED;
void gfx_portrait(uint8_t id, uint8_t x, uint8_t y) BANKED;
void gfx_portrait_two(uint8_t id, uint8_t x, uint8_t y) BANKED;
void gfx_car_show(uint8_t ride, uint8_t x, uint8_t y, uint8_t dir) BANKED;
void gfx_load_cars(void) BANKED;
uint8_t ride_color(uint8_t ride) BANKED;
void gfx_menu_palettes(void) BANKED;
/* The track screen, the grid and the duel. */
#define BACKDROP_TILE 16                /* VRAM bank 1, after the icons */
void gfx_backdrop(uint8_t track) BANKED;
void gfx_face(uint8_t rival, uint8_t x, uint8_t y, uint8_t slot) BANKED;   /* slot 0-2 */
void gfx_accent_palette(void) BANKED;
void gfx_duel_face(uint8_t rival) BANKED;
void gfx_road_palette(uint8_t district, uint8_t slot) BANKED;
void gfx_car_palette(uint8_t slot, uint8_t colors) BANKED;

#endif
