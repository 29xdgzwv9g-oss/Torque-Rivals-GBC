#ifndef TRACK_H
#define TRACK_H

#include "common.h"

/* Metatile ids. The first 16 are the district's own (res/districts/NAME.png), the
   last 8 are the same everywhere (res/tracktiles.png), so signals never change.
   A tower is four metatiles: the lower two sit 8 after the upper two. */
enum {
    MT_ROAD, MT_MANHOLE, MT_MARKING, MT_WATER, MT_TOWER_A, MT_TOWER_B = 6,
    MT_SIGN = 8, MT_PLANTER, MT_ROOF, MT_VENT,
    MT_BARRIER = 16, MT_BOOST, MT_SLUDGE, MT_HAZARD, MT_FINISH, MT_ROUGH, MT_CRATE, MT_PIT
};

#define MAX_WPS      26
#define MAX_PICKUPS  4
#define GRID_SLOTS   5

typedef struct {
    const char *map;
    const char *name;
    uint8_t w, h, angle, laps;
} TrackSrc;

extern uint8_t  wp_count;
extern uint16_t wp_x[MAX_WPS], wp_y[MAX_WPS];      /* pixel centers */
extern uint16_t grid_x[GRID_SLOTS], grid_y[GRID_SLOTS];
extern uint8_t  pickup_count;
extern uint16_t pickup_x[MAX_PICKUPS], pickup_y[MAX_PICKUPS];

void track_copy_a(uint8_t idx) BANKED;
void track_copy_b(uint8_t idx) BANKED;
void track_name_a(uint8_t idx, char *out) BANKED;
void track_name_b(uint8_t idx, char *out) BANKED;

void track_load(uint8_t track, uint8_t traps) BANKED;   /* accepts TRACK_REVERSE */
void track_name(uint8_t idx, char *out) BANKED;
void track_draw_all(uint16_t camx, uint16_t camy) BANKED;
void track_scroll(uint16_t camx, uint16_t camy) BANKED;

#endif
