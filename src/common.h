#ifndef COMMON_H
#define COMMON_H

#include <gbdk/platform.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "balance.h"

/* ---------------------------------------------------------------- game size */
#define NUM_DRIVERS   3
#define NUM_RACES     7
#define NUM_TRACKS    9
#define FINAL_RACE    (NUM_RACES - 1)
#define ZERO_POINT    (NUM_TRACKS - 1)
#define MAX_STRIKES   3
#define MAX_HEAT      5
#define NO_ITEM       0xFF

/* Lead IDs also identify their Bond, portrait and AI car. */
enum { DRV_VANCE, DRV_SABLE, DRV_HEX };
#define NUM_LEADS 2
#define PARTNER(id) (run.bond[id] >= 2)
enum { STOP_EVENT, STOP_MARKET, STOP_PIT, STOP_NONE };
enum { MUT_NONE, MUT_BOUNTY, MUT_REDLINE, MUT_RAIN };
enum { STEP_MAP, STEP_RACE, STEP_DRAFT, STEP_STOP };
enum { W_BLASTER, W_MISSILE, W_MINES, W_EMP, W_OIL, W_RAIL, NUM_WEAPONS };
enum {
    MOD_SCRAP, MOD_OVERCLOCK, MOD_RICOCHET, MOD_GHOST, MOD_JAMMER, MOD_NITRO,
    MOD_MAGNET, MOD_SPIKE, MOD_LEECH, MOD_SLIPSTREAM, MOD_AUTOREPAIR, MOD_BOUNTY,
    /* Cursed rewards: Elite or Black Market. */
    MOD_GLASS, MOD_OVERDRIVE, MOD_BLOODMONEY, MOD_PHANTOM,
    NUM_MODS
};
#define MAX_MODS 3
enum { CH_ENGINE, CH_PLATING, CH_TIRES, CH_RACK, NUM_CHASSIS };
#define MAX_CHASSIS_LEVEL 3

enum {
    P_VANCE, P_SABLE, P_HEX, P_STATIC, P_ZERO, NUM_PORTRAITS
};

enum { END_VANCE, END_SABLE, END_CREW, END_WANTED, END_ASH, NUM_ENDINGS };

enum { FRONT, REAR };
#define WEAPON_SLOT(w) (((w) == W_MINES || (w) == W_EMP || (w) == W_OIL) ? REAR : FRONT)
#define STR_VALUE(x) #x
#define STR(x) STR_VALUE(x)

typedef struct {
    uint8_t speed, armor, handling, ammo, front, rear;
} DriverStats;
extern const DriverStats drivers[NUM_DRIVERS];
uint8_t player_armor(void);

/* Route state is saved at each decision boundary. Track IDs are not
   race indices: any of the first eight tracks can be in a contract. */
typedef struct {
    uint8_t driver, race, strikes, heat;
    uint16_t cred;
    uint8_t bond[NUM_LEADS], quest;
    uint8_t weapon[2], mods[MAX_MODS], chassis[NUM_CHASSIS];
    uint8_t hard, step, visited, track, stop, mutator, featured;
    uint8_t enforcer, gauntlet, result, elite_reward;
    uint16_t seed;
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
    uint8_t  race_track;           /* 0..2 = race music 1..3 */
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
void gain_bond(uint8_t lead);

#endif
