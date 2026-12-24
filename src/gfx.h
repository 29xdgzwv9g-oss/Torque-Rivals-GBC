#ifndef GFX_H
#define GFX_H

#include "common.h"

/*
 * VRAM tile layout. Bank 0, shared by background and sprites:
 *   0-63    font (ASCII 32-95)
 *   64-79   UI tiles (res/ui.png)
 *   80-111  effects, 8 cells of 16x16 (res/sprites.png)         -- races
 *   112-207 track metatiles, 24 of 16x16 (res/districts/NAME.png, then
 *           res/tracktiles.png)                                 -- races
 *   216-231 navigation arrows (races only; reuse menu portrait tiles)
 *   216-251 portrait, 6x6 tiles (res/portraits/NAME.png)        -- menus
 *   80-159  big letters on the record screen
 *   80-187  three faces on the rivals screen; 80-229 the map on the track screen
 * Bank 1:
 *   0-15    icons (res/icons.png), always loaded
 *   16-115  car shapes, 5 cells for each car (res/cars.png)     -- races, car select
 *   16-215  title picture (res/title.png)                       -- title screen
 *   16-255  the picture of an ending (res/endings/NAME.png)
 *   16-155  the picture on the track screen (res/backdrops/NAME.png)
 */
#define FONT_BASE      0
#define UI_BASE        64
#define SPR_BASE       80
#define TRACK_BASE     112
#define PORTRAIT_BASE  216
#define CAR_BASE       16
#define TITLE_BASE     16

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

/* Effect cells (16x16). Cells marked "pair" hold two 8x16 objects. */
#define CELL_BOOM1     0
#define CELL_BOOM2     1
#define CELL_OIL       2
#define CELL_MINE_CRATE 3  /* pair: mine | crate */
#define CELL_SHOTS     4   /* pair: bullet | missile */
#define CELL_RAIL_SPARK 5  /* pair: rail | spark */
#define CELL_EMP       6
#define CELL_RAIN_STAR 7   /* pair: rain streak | lucky star */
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
/* A face uses two palettes. */
#define PAL_PORTRAIT   7      /* and 1 */
#define PAL_PORTRAIT2  6      /* the picture on the track screen, with 7 */

/* Car shapes, in the order of the rows in res/cars.png. The first four match RIDE_*. */
enum { BODY_COUPE, BODY_TRUCK, BODY_WEDGE, BODY_VOLT, BODY_POLICE, BODY_ZERO };
#define CAR_TILE(slot) ((uint8_t)(CAR_BASE + (slot) * 20))

/* Sprite palette slots */
#define SPAL_PLAYER    0
#define SPAL_ENFORCER  4
#define SPAL_FX        5
#define SPAL_PICKUP    6
#define SPAL_DROP      7

void gfx_load_common(void) BANKED;
void gfx_load_race(uint8_t district) BANKED;
void gfx_race_anim(uint8_t phase, uint8_t siren) BANKED;
void gfx_load_title(void) BANKED;
void gfx_portrait(uint8_t id, uint8_t x, uint8_t y) BANKED;
void gfx_car_show(uint8_t ride, uint8_t x, uint8_t y, uint8_t dir) BANKED;
void gfx_load_cars(void) BANKED;
uint8_t ride_color(uint8_t ride) BANKED;
void gfx_menu_palettes(void) BANKED;
void gfx_big_char(uint8_t x, uint8_t y, uint8_t tile, char c) BANKED;      /* 16x16, four tiles */
/* The track screen and the rivals screen. */
#define BACKDROP_TILE 16                /* VRAM bank 1 */
void gfx_backdrop(uint8_t track) BANKED;
void gfx_ending(uint8_t id) BANKED;                                        /* END_*, rows 0-11 */
void gfx_face(uint8_t rival, uint8_t x, uint8_t y, uint8_t slot) BANKED;   /* slot 0-2 */
void gfx_accent_palette(void) BANKED;
void gfx_load_arms(void) BANKED;                        /* the narrow weapon names, after the faces */
void gfx_arm(uint8_t x, uint8_t y, uint8_t weapon) BANKED;
void gfx_load_body(uint8_t slot, uint8_t body) BANKED;
void gfx_car_palette(uint8_t slot, uint8_t colors) BANKED;

#endif
