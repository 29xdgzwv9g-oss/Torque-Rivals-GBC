#ifndef COMMON_H
#define COMMON_H

#include <gbdk/platform.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "balance.h"

/* ---------------------------------------------------------------- game size */
#define NUM_DRIVERS   4
#define NUM_RACES     9      /* 4 districts x 2 races + the final */
#define NUM_TRACKS    9
#define FINAL_RACE    8
#define MAX_STRIKES   3
#define MAX_HEAT      5
#define NO_ITEM       0xFF

enum { FAC_GANG, FAC_CORP, FAC_NET, NUM_FACTIONS };
enum { DRV_KAITO, DRV_RIN, DRV_TETSU, DRV_HEX };
enum { W_BLASTER, W_MISSILE, W_MINES, W_EMP, W_OIL, W_RAIL, NUM_WEAPONS };
enum {
    MOD_SCRAP, MOD_OVERCLOCK, MOD_RICOCHET, MOD_GHOST, MOD_JAMMER, MOD_NITRO,
    MOD_MAGNET, MOD_SPIKE, MOD_LEECH, MOD_SLIPSTREAM, MOD_AUTOREPAIR, MOD_BOUNTY,
    /* black market only, each has a downside */
    MOD_GLASS, MOD_OVERDRIVE, MOD_BLOODMONEY, MOD_PHANTOM,
    NUM_MODS
};
#define NUM_COMMON_MODS 12
#define MAX_MODS 3
enum { CH_ENGINE, CH_PLATING, CH_TIRES, CH_RACK, NUM_CHASSIS };
#define MAX_CHASSIS_LEVEL 3

enum {
    P_KAITO, P_RIN, P_TETSU, P_HEX, P_STATIC, P_ZERO, P_MAMA, P_SATO, P_ECHO,
    NUM_PORTRAITS
};

enum { END_GANG, END_CORP, END_NET };

enum { FRONT, REAR };
#define WEAPON_SLOT(w) (((w) == W_MINES || (w) == W_EMP || (w) == W_OIL) ? REAR : FRONT)
#define STR_VALUE(x) #x
#define STR(x) STR_VALUE(x)

typedef struct {
    uint8_t speed, armor, handling, ammo, front, rear;
} DriverStats;
extern const DriverStats drivers[NUM_DRIVERS];
uint8_t player_armor(void);

/* run.flags */
#define FLAG_BET       0x01   /* bet with Zero: bonus Cred if you win the final */
#define FLAG_GAUNTLET  0x02   /* next race: enforcer hunts you (Bust choice) */
#define FLAG_VETERAN   0x04

/* ---------------------------------------------------------------- state */
typedef struct {
    uint8_t  driver;
    uint8_t  race;                 /* index of the next race, 0..8 */
    uint8_t  strikes;
    uint8_t  heat;
    uint16_t cred;
    int8_t   faction[NUM_FACTIONS];/* -5..+5 standing */
    uint8_t  weapon[2];            /* front and rear, also in v1 saves after migration */
    uint8_t  mods[MAX_MODS];
    uint8_t  chassis[NUM_CHASSIS];
    uint8_t  flags;
    uint16_t events_seen;
    uint8_t  total_kills;
    uint8_t  hard;
} RunState;

typedef struct {
    uint8_t  magic[4];
    uint8_t  version;
    uint8_t  unlocked;             /* bit per driver */
    uint8_t  endings;              /* bit per ending */
    uint8_t  runs_played;
    uint8_t  runs_won;
    uint8_t  music_on;
    uint8_t  sfx_on;
    uint8_t  hard_unlocked;
    uint16_t best_lap[NUM_TRACKS]; /* frames, 0 = none */
    uint8_t  has_run;
    RunState run;
    uint8_t  checksum;
} SaveData;

extern RunState run;
extern SaveData save;

/* Race inputs and results, shared between the run loop and the race. */
extern uint8_t  race_enforcer;     /* 0 none, 1 enforcer joins, 2 gauntlet hunter */
extern uint8_t  race_place;        /* player finish place 1..4 */
extern uint8_t  race_kills;
extern uint8_t  race_wrecked;
extern uint8_t  race_enforcer_down;
extern uint16_t race_bounty;
extern uint16_t race_best_lap;
extern uint8_t  race_retired;

/* Shared scratch text buffer for strings copied out of other ROM banks. */
extern char strbuf[40];

/* ---------------------------------------------------------------- util.c */
extern uint8_t joy, joy_prev, joy_pressed;
extern uint8_t scx_shadow, scy_shadow;
extern uint8_t hud_split;
extern uint8_t frame_count;

void input_update(void);
void frame(void);
void wait_frames(uint8_t n);
uint8_t wait_button(void);
uint8_t rng(void);
uint8_t rng_range(uint8_t n);
void rng_seed(uint16_t s);

void screen_off(void);
void screen_on(void);
void cls(void);
void print(uint8_t x, uint8_t y, const char *s);
void print_num(uint8_t x, uint8_t y, uint16_t n, uint8_t width);
const char *print_wrap(uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *s);
void put_tile(uint8_t x, uint8_t y, uint8_t tile);
void fill_area(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t tile);
void attr_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t attr);
void draw_box(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void draw_bar(uint8_t x, uint8_t y, uint8_t filled, uint8_t len);
void hide_all_sprites(void);
uint8_t num_to_str(char *out, uint16_t n);
void str_copy(char *dst, const char *src);

void load_tiles_banked(uint8_t bank, const uint8_t *data, uint8_t first, uint8_t count);
void load_sprite_cells(uint8_t bank, const uint8_t *data, uint8_t first, uint8_t cells, uint8_t cells_per_row);
void load_map_banked(uint8_t bank, const uint8_t *map, uint8_t x, uint8_t y, uint8_t w, uint8_t h);

/* ---------------------------------------------------------------- track map (WRAM) */
#define TRACK_MAX_CELLS 2048
extern uint8_t  track_map[TRACK_MAX_CELLS];
extern uint16_t track_row[64];
extern uint8_t  track_w, track_h;
extern uint8_t  track_laps, track_angle;
uint8_t surf_at(uint16_t px, uint16_t py);
extern const int8_t sin32[40];
uint8_t angle_to(int16_t dx, int16_t dy);

/* surface types */
enum { SURF_ROAD, SURF_SOLID, SURF_BOOST, SURF_SLOW, SURF_HAZARD, SURF_ROUGH, SURF_PIT };

/* run helpers in main.c */
uint8_t has_mod(uint8_t mod);
int8_t top_faction(void);

#endif
