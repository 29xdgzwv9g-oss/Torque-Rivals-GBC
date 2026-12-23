#ifndef COMMON_H
#define COMMON_H

#include <gbdk/platform.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "balance.h"

/* ---------------------------------------------------------------- game size */
#define NUM_RIDES     4
#define NUM_RACES     10
#define NUM_TRACKS    9
#define FINAL_RACE    (NUM_RACES - 1)
#define CREW_RACE(r)  ((r) == 7 || (r) == 8)   /* Zero's crew; he holds Sable */
#define ZERO_POINT    (NUM_TRACKS - 1)
#define MAX_STRIKES   3      /* missed goals that end the season */
#define MAX_PLUS      3      /* New Game + gets harder this many times */
#define MAX_HEARTS    6
#define HEARTS_ALLY   3      /* Sable stops shooting at you, and turns on Zero */
#define HEARTS_LOVE   5      /* the best ending */
#define MAX_CRED      9999
#define NO_ITEM       0xFF

/* You are always Vance. The car is the play style. */
enum { RIDE_CROSSFIRE, RIDE_BRUTE, RIDE_STILETTO, RIDE_VOLT };

/* Race, sometimes a scene, then the garage. */
enum { STEP_RACE, STEP_GARAGE, STEP_STORY, STEP_END };

/* A twist changes one rule, so nine circuits can fill a longer season. */
enum { TW_CLEAR, TW_RAIN, TW_TRAPS, TW_TURBO, TW_BOUNTY, TW_PATROL, NUM_TWISTS };
#define TRACK_REVERSE 0x80   /* flag in run.track[] */
#define TRACK_ID(t)   ((t) & 0x7F)

/* Side goals taken in a story scene. They pay out on Results. */
enum { BET_NONE, BET_SABLE, BET_WRECKS, BET_VOLT,
/* A rival's dare is a bet too, but it lasts for one race start, win or lose. */
       DARE_LEAD, DARE_WRECKS, DARE_LUCKY, DARE_SLIDES, DARE_SAFE, DARE_NO_GUN, DARE_NO_TURBO };
#define IS_DARE(b) ((b) >= DARE_LEAD)
enum { DARE_OPEN, DARE_WON, DARE_LOST };
#define BET_HEARTS    2
enum { PRIZE_NONE, PRIZE_SABLE, PRIZE_THRONE };

enum { W_BLASTER, W_MISSILE, W_MINES, W_EMP, W_OIL, W_RAIL, NUM_WEAPONS };

/* Common, then rare, then risky: each range has its own price. */
enum {
    MOD_RICOCHET, MOD_DICE, MOD_OVERCLOCK, MOD_NITRO, MOD_SLIPSTREAM, MOD_LONGBURN,
    MOD_SPIKE, MOD_SCRAP, MOD_GHOST,
    MOD_TWIN, MOD_LEECH, MOD_SHOCK, MOD_AUTOREPAIR,
    MOD_GLASS, MOD_OVERDRIVE, MOD_PHANTOM,
    NUM_MODS
};
#define MOD_FIRST_RARE  MOD_TWIN
#define MOD_FIRST_RISKY MOD_GLASS
#define MAX_MODS 3
/* Two mods of one class switch on that class's set bonus. */
enum { CLASS_ATTACK, CLASS_SPEED, CLASS_ARMOR, NUM_CLASSES };

/* Tune-ups never use a slot. */
enum { CH_ENGINE, CH_PLATING, CH_TIRES, CH_RACK, NUM_TUNES };
#define MAX_TUNE_LEVEL 6

enum { P_VANCE, P_SABLE, P_HEX, P_STATIC, P_ZERO, P_RAZOR, P_JINX, P_KAGE, P_BLITZ,
       P_SABLE_WARM, NUM_PORTRAITS };

enum { END_GOLDEN, END_TAILLIGHTS, END_ASH, END_THRONE, NUM_ENDINGS };

enum { FRONT, REAR };
#define WEAPON_SLOT(w) (((w) == W_MINES || (w) == W_EMP || (w) == W_OIL) ? REAR : FRONT)
#define STR_VALUE(x) #x
#define STR(x) STR_VALUE(x)

typedef struct {
    uint8_t speed, armor, handling, ammo, front, rear;
} RideStats;
extern const RideStats rides[NUM_RIDES];
uint8_t player_armor(void);

/* The whole season is rolled when it starts, then saved at every step. */
typedef struct {
    uint8_t ride, race, retries, hearts;
    uint16_t cred, score;
    uint8_t bet, prize;
    uint8_t weapon[2], mods[MAX_MODS], tune[NUM_TUNES];
    uint8_t plus, step, result, place;
    uint8_t track[NUM_RACES], twist[NUM_RACES];
    uint16_t seed;
    uint8_t strikes;
    uint8_t won;                   /* a part won on a dare, waiting in the garage: id + 1 */
    /* For the leaderboards. */
    char name[3];                  /* initials, or 0 until you earn a place */
    uint8_t dares;                 /* dares won */
    uint16_t damage;               /* armor you took off other cars */
    uint32_t time;                 /* race clock in frames, every start added up */
    uint8_t unranked;              /* New Game +, or not counted from the start */
} RunState;

typedef struct {
    uint8_t  magic[4];
    uint8_t  version;
    uint8_t  unlocked;             /* bit per ride */
    uint8_t  endings;              /* bit per ending */
    uint8_t  runs_played;
    uint8_t  runs_won;
    uint8_t  music_on;
    uint8_t  sfx_on;
    uint8_t  plus_unlocked;
    uint8_t  race_song;            /* 0 = changes every act, 1..3 = fixed */
    uint8_t  has_run;
    RunState run;
    RunState champ;                /* the car that beat Zero, for New Game + */
    uint8_t  checksum;
} SaveData;

extern RunState run;
extern SaveData save;

/* Race inputs and results, shared between the run loop and the race. */
extern uint8_t  race_enforcer;     /* 1 = on the grid from the start */
extern uint8_t  race_place;        /* player finish place 1..4 */
extern uint8_t  race_kills;
extern uint8_t  race_wrecked;
extern uint8_t  race_enforcer_down;
extern uint8_t  race_lucky;
extern uint16_t race_bounty;
extern uint16_t race_best_lap;
extern uint16_t race_damage;       /* armor the player shot, rammed or blew off */
extern uint8_t  race_record;       /* the best lap is a track record */
extern uint8_t  race_retired;
extern uint8_t  race_slides;       /* longest slide chain */
extern uint8_t  race_fired;        /* the player's gun */
extern uint8_t  race_turbo;
extern uint8_t  race_trailed;      /* crossed a lap line behind someone */
extern uint8_t  race_duel;         /* the car in the last-lap duel, or 0 */
extern uint8_t  quit_title;        /* leave for the title at the next safe point */
extern uint8_t  dare_pay;          /* Cred to win in this race's dare... */
extern uint8_t  dare_part;         /* ...or the part, or NO_ITEM */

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
void put_icon(uint8_t x, uint8_t y, uint8_t icon, uint8_t pal);
void fill_area(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t tile);
void attr_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t attr);
void title_page(const char *s);
void draw_box(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void draw_bar(uint8_t x, uint8_t y, uint8_t filled, uint8_t len);
void hide_all_sprites(void);
uint8_t num_to_str(char *out, uint16_t n);
void str_copy(char *dst, const char *src);

void load_tiles_banked(uint8_t bank, const uint8_t *data, uint8_t first, uint8_t count);
void load_sprite_cells(uint8_t bank, const uint8_t *data, uint8_t first, uint8_t cells, uint8_t cells_per_row);
void copy_banked(uint8_t bank, const void *src, void *dst, uint8_t size);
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
uint8_t mod_class(uint8_t mod);
uint8_t class_count(uint8_t cls);
void change_hearts(int8_t n);
void change_cred(int16_t n);
uint8_t goal_place(void);

#endif
