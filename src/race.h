#ifndef RACE_H
#define RACE_H

#include "common.h"

#define MAX_CARS    5
#define PLAYER      0
#define ENF         4      /* enforcer slot */
#define NO_CAR      0xFF

enum { CS_OFF, CS_RACING, CS_WRECKED, CS_FINISHED };

#define BOOST_COST  32
#define WP_RADIUS   64     /* full width including diagonal corners and pit bays */

/*
 * Units: x, y are 1/16 pixel. vx, vy are 1/16 pixel per frame.
 * speed is 1/64 pixel per frame along the heading. ang is 0-255 (0 = up, clockwise).
 */
typedef struct {
    uint16_t x, y;
    int16_t  vx, vy;
    int16_t  speed;
    uint8_t  ang;
    uint8_t  state;
    uint8_t  input, prev_input;
    uint8_t  armor, armor_max;
    uint8_t  boost, boost_max, boost_t;
    uint8_t  weapon[2], ammo[2], ammo_max;
    uint8_t  cooldown[2], reload;
    uint8_t  drift, drift_dir, pit_tick;
    uint8_t  passed, next_wp;
    uint8_t  timer;
    uint8_t  spin, emp, invuln, ghost_used, stuck;
    uint8_t  place, finish;
    uint8_t  kills, wrecks;
    uint8_t  pal;
    uint16_t top, base_top;
    uint8_t  accel, turn;
    uint8_t  ram, ram_cd;
    uint8_t  aggr;
    uint8_t  surf;
    uint8_t  last_attacker;
    uint8_t  bump_cd;
    uint16_t px, py;   /* x, y in whole pixels, refreshed once per frame */
} Car;

extern Car cars[MAX_CARS];
extern uint16_t cam_x, cam_y;
extern uint16_t player_mods;
extern uint16_t race_frames;
extern uint8_t  finish_count;
extern uint8_t shake, hitstop, kill_victim;
extern uint8_t  race_rival[3];
extern uint8_t  race_places[4];

/* The player's flow: slides link into bigger boosts, speed brings luck, and
   wrecks bring turbo, then heat, then the Enforcer. */
extern uint8_t turbo_ask;       /* steps left on a tap the car could not use yet */
extern uint8_t drift_need;               /* steps of slide for a boost */
extern uint8_t slide_chain, slide_window, slide_event;
extern uint8_t lucky_event;
extern uint8_t race_heat, heat_call;     /* flames, and why the Enforcer comes */
enum { HEAT_NONE, HEAT_WRECKS, HEAT_BOSS };
extern uint8_t tire_level;               /* quarter steps of extra steering */
extern uint8_t siren, enf_ahead;
extern uint8_t fair_cd;                  /* steps until an AI may shoot at you */
extern uint8_t sable_ally;

#define PMOD(m) (player_mods & (1u << (m)))

/* race.c */
void race_run(uint8_t track) BANKED;
void car_respawn(uint8_t i) BANKED;
uint8_t car_on_screen(uint8_t i) BANKED;
uint8_t dare_status(uint8_t over) BANKED;   /* DARE_OPEN, DARE_WON or DARE_LOST */

void car_physics(uint8_t i);

/* race_ai.c */
void ai_update(uint8_t i) BANKED;

/* weapons.c */
void weapons_reset(void) BANKED;
void weapons_update(void) BANKED;
void fire_weapon(uint8_t i, uint8_t slot) BANKED;
void damage_car(uint8_t victim, uint8_t dmg, uint8_t attacker) BANKED;
void emp_blast(uint8_t i) BANKED;
uint8_t has_drop(uint8_t i) BANKED;

/* rivals.c */
typedef struct {
    uint8_t speed, armor, aggr, ram, front, rear;
} RivalStats;
enum { RIVAL_SABLE, RIVAL_RAZOR, RIVAL_JINX, RIVAL_KAGE, RIVAL_BLITZ, RIVAL_ZERO, NUM_RIVALS };
void rival_stats(uint8_t id, RivalStats *out) BANKED;
void rival_name(uint8_t id, char *out) BANKED;
void choose_rivals(void) BANKED;

#endif
