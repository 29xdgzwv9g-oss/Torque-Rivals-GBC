#ifndef BOARDS_H
#define BOARDS_H

#include "common.h"

/* Four boards rank a whole season; the lap board has one holder per track
   and direction. They keep their own save block, so a new save layout or a
   wiped save never costs anyone a score. */
enum { BOARD_TIME, BOARD_DARES, BOARD_DAMAGE, BOARD_CRED, NUM_BOARDS };
#define BOARD_ROWS 5
#define NUM_LAPS   (2 * NUM_TRACKS)     /* forward, then reversed */

typedef struct {
    char name[3];
    uint16_t value;
    uint16_t time;                      /* tenths of a second; settles ties */
} Score;

typedef struct {
    char name[3];
    uint16_t frames;
} Lap;

typedef struct {
    uint8_t magic[2];
    uint8_t version;
    char last[3];                       /* the initials offered next time */
    Score score[NUM_BOARDS][BOARD_ROWS];
    Lap lap[NUM_LAPS];
    uint8_t checksum;
} Boards;

void boards_load(void) BANKED;
void boards_reset(void) BANKED;
/* Records from saves made before there were boards. */
void boards_import(const uint8_t *laps, uint8_t count, uint16_t cred) BANKED;

void lap_text(uint8_t track, char *out) BANKED;       /* "LAP RECORD ZER 21.4" */
uint8_t lap_submit(uint8_t track, uint16_t frames) BANKED;   /* 1 = new record */
void lap_sign(void) BANKED;             /* asks for initials after a lap record */
void season_submit(uint8_t won) BANKED;
void season_screen(uint8_t won) BANKED; /* the tally, initials and new ranks */
void boards_screen(uint8_t attract) BANKED;

#endif
