/* Shots, dropped hazards, ammo crates, damage and wrecks. */
#pragma bank 255

#include "common.h"
#include "gfx.h"
#include "music.h"
#include "track.h"
#include "race.h"

#define MAX_SHOTS 6
#define MAX_DROPS 4
#define MAX_FX    2

/* Guide: 0, cars: 1-10, exhaust: 35. */
#define SPR_SHOTS   11
#define SPR_DROPS   17
#define SPR_PICKUPS 25
#define SPR_EMP     29
#define SPR_FX      31

#define SPARK_TILE  ((uint8_t)(CELL_TILE(CELL_RAIL_SPARK) + 2))
#define STAR_TILE   ((uint8_t)(CELL_TILE(CELL_RAIN_STAR) + 2))
#define CRATE_TILE  ((uint8_t)(CELL_TILE(CELL_MINE_CRATE) + 2))
#define MISSILE_TILE ((uint8_t)(CELL_TILE(CELL_SHOTS) + 2))

typedef struct {
    uint16_t x, y;
    int16_t vx, vy;
    uint8_t type, owner, life, ang, target, hitmask, bounces, rolled;
} Shot;

typedef struct {
    uint16_t x, y;
    uint16_t life;
    uint8_t type, owner, uses;
} Drop;

typedef struct {
    uint16_t x, y;
    uint8_t t, big;
} Fx;

static Shot shots[MAX_SHOTS];
static Drop drops[MAX_DROPS];
static Fx fx[MAX_FX];
static uint16_t pickup_timer[MAX_PICKUPS];
static uint16_t emp_x, emp_y;
static uint8_t emp_t;
static uint8_t next_fx;
static uint8_t grip[MAX_CARS];   /* no second spin right after the first */
static uint8_t unlucky;

enum { FX_SPARK, FX_BOOM, FX_STAR };

static const uint8_t cooldowns[NUM_WEAPONS] = WEAPON_COOLDOWN_INIT;
static const uint8_t damage[NUM_WEAPONS] = WEAPON_DAMAGE_INIT;

static int16_t iabs(int16_t v) { return v < 0 ? -v : v; }

void weapons_reset(void) BANKED {
    uint8_t i;
    for (i = 0; i < MAX_SHOTS; i++) shots[i].life = 0;
    for (i = 0; i < MAX_DROPS; i++) drops[i].life = 0;
    for (i = 0; i < MAX_FX; i++) fx[i].t = 0;
    for (i = 0; i < MAX_PICKUPS; i++) pickup_timer[i] = 0;
    for (i = 0; i < MAX_CARS; i++) grip[i] = 0;
    emp_t = unlucky = 0;
}

static void fx_spawn(uint16_t x, uint16_t y, uint8_t big) {
    Fx *f = &fx[next_fx];
    next_fx = (next_fx + 1) & (MAX_FX - 1);
    f->x = x;
    f->y = y;
    f->t = big == FX_BOOM ? 24 : big ? 16 : 10;
    f->big = big;
}

/* ---------------------------------------------------------------- damage */
static void wreck(uint8_t v, uint8_t att) {
    Car *c = &cars[v];
    Car *p = &cars[PLAYER];
    uint16_t bounty;
    c->state = CS_WRECKED;
    c->timer = 90;
    c->armor = 0;
    c->speed = 0;
    c->vx = c->vy = 0;
    c->wrecks++;
    fx_spawn(c->x, c->y, FX_BOOM);
    if (v == PLAYER) race_wrecked++;
    if (car_on_screen(v) || att == PLAYER) {
        sfx(SFX_EXPLODE);
        hitstop = 2;
        shake = 6;
    }
    if (att < MAX_CARS && att != v) {
        cars[att].kills++;
        if (att == PLAYER) {
            race_kills++;
            kill_victim = v;
            /* Violence is momentum: a wreck is a free turbo. */
            p->boost += PERKS_TAKEDOWN_BOOST;
            if (p->boost > p->boost_max) p->boost = p->boost_max;
            bounty = v == ENF ? PAY_ENFORCER : PAY_WRECK;
            if (run.twist[run.race] == TW_BOUNTY) bounty *= 3;
            race_bounty += bounty;
            if (v == ENF) {
                race_enforcer_down = 1;
                race_heat = 0;
            } else if (race_rival[v - 1] == RIVAL_ZERO) {
                /* Wrecking the champion always brings him. */
                race_heat = AI_HEAT_LIMIT;
                heat_call = HEAT_BOSS;
            } else if (cars[ENF].state == CS_OFF && race_heat < AI_HEAT_LIMIT) {
                if (++race_heat == AI_HEAT_LIMIT) heat_call = HEAT_WRECKS;
            }
            if (PMOD(MOD_SCRAP)) {
                p->armor += MODS_SCRAP_REPAIR;
                if (p->armor > p->armor_max) p->armor = p->armor_max;
            }
        }
    }
}

void damage_car(uint8_t victim, uint8_t dmg, uint8_t attacker) BANKED {
    Car *c = &cars[victim];
    Car *p = &cars[PLAYER];
    if (c->state != CS_RACING || c->invuln) return;
    if (victim == PLAYER) {
        if (PMOD(MOD_GHOST) && !c->ghost_used) {
            c->ghost_used = 1;
            fx_spawn(c->x, c->y, 0);
            sfx(SFX_ZAP);
            return;
        }
        if (PMOD(MOD_GLASS)) dmg *= MODS_GLASS_MULTIPLIER;
        /* His gun is a warning. The pressure is the point. */
        if (attacker == ENF && dmg > 1) dmg >>= 1;
    }
    if (attacker == PLAYER && victim != PLAYER) {
        if (PMOD(MOD_GLASS)) dmg *= MODS_GLASS_MULTIPLIER;
        if (PMOD(MOD_LEECH) && p->armor < p->armor_max) {
            p->armor += MODS_LEECH_REPAIR;
            if (p->armor > p->armor_max) p->armor = p->armor_max;
        }
        if (PMOD(MOD_OVERCLOCK) || run.ride == RIDE_CROSSFIRE) {
            p->boost += (PMOD(MOD_OVERCLOCK) ? MODS_OVERCLOCK_BOOST : 0) +
                        (run.ride == RIDE_CROSSFIRE ? PERKS_CROSSFIRE_BOOST : 0);
            if (p->boost > p->boost_max) p->boost = p->boost_max;
        }
    }
    /* What the hit took off, so a big gun gains nothing on a dying car. */
    if (attacker == PLAYER && victim != PLAYER) race_damage += dmg < c->armor ? dmg : c->armor;
    c->last_attacker = attacker;
    fx_spawn(c->x, c->y, 0);
    if (car_on_screen(victim)) {
        sfx(SFX_HIT);
        if (dmg >= 4) shake = 4;
    }
    if (dmg >= c->armor) wreck(victim, attacker);
    else c->armor -= dmg;
}

/* ---------------------------------------------------------------- firing */
static uint8_t can_target(uint8_t shooter, uint8_t j) {
    if (j == shooter || cars[j].state != CS_RACING) return 0;
    if (shooter == ENF && j != PLAYER) return 0;
    if (j == PLAYER && (PMOD(MOD_PHANTOM) ||
        (sable_ally && shooter != ENF && race_rival[shooter - 1] == RIVAL_SABLE))) return 0;
    return 1;
}

static uint8_t pick_target(uint8_t i) {
    Car *c = &cars[i];
    uint8_t j, best = NO_CAR, rel;
    int16_t dx, dy, d, bestd = 220;
    for (j = 0; j < MAX_CARS; j++) {
        if (!can_target(i, j)) continue;
        dx = (int16_t)cars[j].px - (int16_t)c->px;
        dy = (int16_t)cars[j].py - (int16_t)c->py;
        d = iabs(dx) + iabs(dy);
        rel = angle_to(dx, dy) - c->ang;
        if (d < bestd && (rel < 48 || rel > 208)) { bestd = d; best = j; }
    }
    return best;
}

static void shot_velocity(Shot *s) {
    uint8_t a = s->ang >> 3;
    int16_t dx = sin32[a], dy = -sin32[a + 8];
    switch (s->type) {
    case W_BLASTER: s->vx = dx + (dx >> 2); s->vy = dy + (dy >> 2); break;
    case W_MISSILE: s->vx = dx + (dx >> 1); s->vy = dy + (dy >> 1); break;
    default:        s->vx = dx + (dx >> 1) + (dx >> 2); s->vy = dy + (dy >> 1) + (dy >> 2); break;
    }
}

static uint8_t spawn_shot(uint8_t i, uint8_t w, int8_t side) {
    Car *c = &cars[i];
    Shot *s;
    uint8_t k, a = c->ang >> 3;
    for (k = 0; k < MAX_SHOTS; k++) if (!shots[k].life) break;
    if (k == MAX_SHOTS) return 0;
    s = &shots[k];
    s->type = w;
    s->owner = i;
    s->ang = c->ang;
    s->x = c->x + sin32[a] * 3 + sin32[a + 8] * side;
    s->y = c->y - sin32[a + 8] * 3 + sin32[a] * side;
    shot_velocity(s);
    if (w != W_MISSILE) { s->vx += c->vx; s->vy += c->vy; }
    s->life = w == W_BLASTER ? 28 : w == W_MISSILE ? 80 : 26;
    s->target = w == W_MISSILE ? pick_target(i) : NO_CAR;
    s->hitmask = 0;
    s->bounces = s->rolled = 0;
    return 1;
}

static void spawn_drop(uint8_t i, uint8_t w) {
    Car *c = &cars[i];
    Drop *d;
    uint8_t k, n, a = c->ang >> 3;
    for (k = 0; k < MAX_DROPS; k++) if (!drops[k].life) break;
    if (k == MAX_DROPS) {
        k = 0;
        for (n = 1; n < MAX_DROPS; n++) if (drops[n].life < drops[k].life) k = n;
    }
    d = &drops[k];
    d->type = w;
    d->owner = i;
    d->x = c->x - sin32[a] * 3;
    d->y = c->y + sin32[a + 8] * 3;
    d->life = 300;
    d->uses = 3;
}

uint8_t has_drop(uint8_t i) BANKED {
    uint8_t k;
    for (k = 0; k < MAX_DROPS; k++)
        if (drops[k].life && drops[k].owner == i) return 1;
    return 0;
}

void emp_blast(uint8_t i) BANKED {
    Car *c = &cars[i], *t;
    uint8_t j;
    for (j = 0; j < MAX_CARS; j++) {
        if (j == i) continue;
        t = &cars[j];
        if (t->state != CS_RACING) continue;
        if (iabs((int16_t)t->px - (int16_t)c->px) + iabs((int16_t)t->py - (int16_t)c->py) > 60) continue;
        t->emp = 60;
        t->boost_t = 0;
        damage_car(j, damage[W_EMP], i);
    }
    emp_x = c->x;
    emp_y = c->y;
    emp_t = 24;
}

void fire_weapon(uint8_t i, uint8_t s) BANKED {
    Car *c = &cars[i];
    uint8_t w = c->weapon[s];
    if (w == NO_ITEM || c->cooldown[s]) return;
    if (!c->ammo[s]) {
        if (i == PLAYER) sfx(SFX_DENY);
        c->cooldown[s] = 20;
        return;
    }
    switch (w) {
    case W_BLASTER: case W_MISSILE: case W_RAIL:
        if (i == PLAYER && PMOD(MOD_TWIN)) {
            if (!spawn_shot(i, w, 1)) return;
            spawn_shot(i, w, -1);
        } else if (!spawn_shot(i, w, 0)) return;
        break;
    case W_MINES: case W_OIL: spawn_drop(i, w); break;
    case W_EMP: emp_blast(i); break;
    }
    c->ammo[s]--;
    c->cooldown[s] = cooldowns[w];
    if (i == PLAYER) {
        if (s == FRONT) race_fired = 1;
        if (class_count(CLASS_ATTACK) >= 2) c->cooldown[s] -= c->cooldown[s] >> 2;
    } else if (s == REAR) c->cooldown[s] = AI_DROP_COOLDOWN;
    if (car_on_screen(i))
        sfx(w == W_EMP ? SFX_EMP : w == W_MISSILE ? SFX_MISSILE : SFX_SHOOT);
}

/* ---------------------------------------------------------------- drawing */
static void spr8(uint8_t s, uint16_t x, uint16_t y, uint8_t tile, uint8_t prop) {
    int16_t sx = (int16_t)(x >> 4) - (int16_t)cam_x;
    int16_t sy = (int16_t)(y >> 4) - (int16_t)cam_y;
    if (sx < -4 || sx > 164 || sy < -8 || sy > 132) { move_sprite(s, 0, 0); return; }
    set_sprite_tile(s, tile);
    set_sprite_prop(s, prop);
    move_sprite(s, sx + 4, sy + 8);
}

static void spr16(uint8_t s, uint16_t x, uint16_t y, uint8_t tile, uint8_t prop) {
    int16_t sx = (int16_t)(x >> 4) - (int16_t)cam_x;
    int16_t sy = (int16_t)(y >> 4) - (int16_t)cam_y;
    if (sx < -8 || sx > 168 || sy < -8 || sy > 132) {
        move_sprite(s, 0, 0);
        move_sprite(s + 1, 0, 0);
        return;
    }
    set_sprite_tile(s, tile);
    set_sprite_tile(s + 1, tile + 2);
    set_sprite_prop(s, prop);
    set_sprite_prop(s + 1, prop);
    move_sprite(s, sx, sy + 8);
    move_sprite(s + 1, sx + 8, sy + 8);
}

static void hide2(uint8_t s) {
    move_sprite(s, 0, 0);
    move_sprite(s + 1, 0, 0);
}

/* ---------------------------------------------------------------- update */
/* LUCKY STRIKE. Each of your shots gets one roll when it reaches a car.
   Winning doubles the damage, and a shot that was going to miss curves in.
   Turbo and slides triple the odds, and a dry spell cannot last. */
static uint8_t lucky_roll(void) {
    Car *p = &cars[PLAYER];
    uint8_t odds = p->boost_t || p->drift >= 3 ? LUCK_FAST : LUCK_BASE;
    if (run.ride == RIDE_VOLT) odds += PERKS_VOLT_LUCK;
    if (PMOD(MOD_DICE)) odds = odds > 127 ? 255 : odds << 1;
    if (++unlucky < LUCK_PITY && rng() >= odds) return 0;
    unlucky = 0;
    return 1;
}

/* Your shots burn off slicks and set off mines, so shooting at the leader
   also clears the road behind them. */
static uint8_t clear_drop(Shot *s) {
    uint8_t k;
    Drop *d = drops;
    for (k = 0; k < MAX_DROPS; k++, d++) {
        if (!d->life || d->owner == PLAYER) continue;
        if (iabs((int16_t)(d->x - s->x)) >= 9 * 16 || iabs((int16_t)(d->y - s->y)) >= 9 * 16) continue;
        d->life = 0;
        fx_spawn(d->x, d->y, FX_BOOM);
        sfx(SFX_HIT);
        return 1;
    }
    return 0;
}

static void update_shots(void) {
    uint8_t k, j, desired, tile, dmg;
    int8_t diff;
    uint16_t nx, ny;
    int16_t dx, dy, reach;
    Shot *s;
    Car *t;
    for (k = 0; k < MAX_SHOTS; k++) {
        s = &shots[k];
        if (!s->life) { move_sprite(SPR_SHOTS + k, 0, 0); continue; }
        s->life--;
        if (s->type == W_MISSILE && s->target != NO_CAR && (frame_count & 1) == 0) {
            t = &cars[s->target];
            if (t->state == CS_RACING) {
                desired = angle_to((int16_t)t->px - (int16_t)(s->x >> 4), (int16_t)t->py - (int16_t)(s->y >> 4));
                diff = (int8_t)(desired - s->ang);
                if (diff > 10) s->ang += 10;
                else if (diff < -10) s->ang -= 10;
                else s->ang = desired;
                shot_velocity(s);
            }
        }
        nx = s->x + s->vx;
        ny = s->y + s->vy;
        if (surf_at(nx >> 4, ny >> 4) == SURF_SOLID) {
            if (s->owner == PLAYER && PMOD(MOD_RICOCHET) && s->bounces < MODS_RICOCHET_BOUNCES) {
                if (surf_at(nx >> 4, s->y >> 4) == SURF_SOLID) s->vx = -s->vx;
                if (surf_at(s->x >> 4, ny >> 4) == SURF_SOLID) s->vy = -s->vy;
                s->bounces++;
                s->target = NO_CAR;
            } else {
                fx_spawn(s->x, s->y, 0);
                s->life = 0;
                move_sprite(SPR_SHOTS + k, 0, 0);
                continue;
            }
        } else {
            s->x = nx;
            s->y = ny;
        }
        if (s->owner == PLAYER && clear_drop(s) && s->type != W_RAIL) {
            s->life = 0;
            move_sprite(SPR_SHOTS + k, 0, 0);
            continue;
        }
        reach = s->owner == PLAYER && !s->rolled ? LUCK_REACH * 16 : 9 * 16;
        for (j = 0; j < MAX_CARS; j++) {
            t = &cars[j];
            if (j == s->owner || t->state != CS_RACING) continue;
            if (s->hitmask & (1 << j)) continue;
            dx = iabs((int16_t)(t->x - s->x));
            if (dx >= reach) continue;
            dy = iabs((int16_t)(t->y - s->y));
            if (dy >= reach) continue;
            dmg = damage[s->type];
            if (s->owner == PLAYER && !s->rolled) {
                s->rolled = 1;
                reach = 9 * 16;
                if (!t->invuln && lucky_roll()) {
                    dmg *= LUCK_MULTIPLIER;
                    s->x = t->x;
                    s->y = t->y;
                    dx = dy = 0;
                    race_lucky++;
                    lucky_event = 1;
                    hitstop = 3;
                    shake = 5;
                    fx_spawn(t->x, t->y, FX_STAR);
                    sfx(SFX_LUCKY);
                }
            }
            if (dx >= 9 * 16 || dy >= 9 * 16) continue;
            damage_car(j, dmg, s->owner);
            if (s->type == W_RAIL) s->hitmask |= 1 << j;
            else { s->life = 0; break; }
        }
        if (!s->life) { move_sprite(SPR_SHOTS + k, 0, 0); continue; }
        tile = CELL_TILE(CELL_RAIL_SPARK);
        if (s->type == W_BLASTER) tile = CELL_TILE(CELL_SHOTS);
        else if (s->type == W_MISSILE) tile = MISSILE_TILE;
        spr8(SPR_SHOTS + k, s->x, s->y, tile, SPAL_FX);
    }
}

static void update_drops(void) {
    uint8_t k, j;
    Drop *d;
    Car *t;
    for (j = 0; j < MAX_CARS; j++) if (grip[j]) grip[j]--;
    for (k = 0; k < MAX_DROPS; k++) {
        d = &drops[k];
        if (!d->life) { hide2(SPR_DROPS + k * 2); continue; }
        d->life--;
        for (j = 0; j < MAX_CARS; j++) {
            t = &cars[j];
            if (t->state != CS_RACING || t->invuln) continue;
            if (j == d->owner && d->life > 270) continue;
            if (iabs((int16_t)(t->x - d->x)) >= 10 * 16 || iabs((int16_t)(t->y - d->y)) >= 10 * 16) continue;
            if (d->type == W_MINES) {
                fx_spawn(d->x, d->y, FX_BOOM);
                damage_car(j, damage[W_MINES], d->owner);
                d->life = 0;
                break;
            } else if (!t->spin && !t->boost_t && !grip[j]) {
                /* Turbo cuts straight through oil. */
                grip[j] = OIL_SPIN + 45;
                t->drift = 0;
                t->spin = OIL_SPIN;
                t->speed >>= 1;
                if (j == PLAYER) sfx(SFX_WALL);
                if (!--d->uses) { d->life = 0; break; }
            }
        }
        if (!d->life || (d->life < 45 && (frame_count & 2))) { hide2(SPR_DROPS + k * 2); continue; }
        if (d->type == W_MINES) {
            spr8(SPR_DROPS + k * 2, d->x, d->y, CELL_TILE(CELL_MINE_CRATE), SPAL_DROP);
            move_sprite(SPR_DROPS + k * 2 + 1, 0, 0);
        } else {
            spr16(SPR_DROPS + k * 2, d->x, d->y, CELL_TILE(CELL_OIL), SPAL_DROP);
        }
    }
}

static void give_pickup(uint8_t j) {
    Car *c = &cars[j];
    uint8_t amt = 3;
    if (j == PLAYER) {
        sfx(SFX_PICKUP);
    }
    c->ammo[0] += amt;
    if (c->ammo[0] > c->ammo_max) c->ammo[0] = c->ammo_max;
    if (c->weapon[1] != NO_ITEM) {
        c->ammo[1] += amt;
        if (c->ammo[1] > c->ammo_max) c->ammo[1] = c->ammo_max;
    }
    c->boost += 16;
    if (c->boost > c->boost_max) c->boost = c->boost_max;
}

static void update_pickups(void) {
    uint8_t k, j;
    Car *t;
    for (k = 0; k < MAX_PICKUPS; k++) {
        if (k >= pickup_count || pickup_timer[k]) {
            if (pickup_timer[k]) pickup_timer[k]--;
            move_sprite(SPR_PICKUPS + k, 0, 0);
            continue;
        }
        for (j = 0; j < MAX_CARS; j++) {
            t = &cars[j];
            if (t->state != CS_RACING || j == ENF) continue;
            if (iabs((int16_t)t->px - (int16_t)pickup_x[k]) >= 12) continue;
            if (iabs((int16_t)t->py - (int16_t)pickup_y[k]) >= 12) continue;
            give_pickup(j);
            pickup_timer[k] = 210;
            break;
        }
        if (pickup_timer[k]) { move_sprite(SPR_PICKUPS + k, 0, 0); continue; }
        spr8(SPR_PICKUPS + k, pickup_x[k] << 4, (pickup_y[k] - ((frame_count >> 3) & 1)) << 4,
             CRATE_TILE, SPAL_PICKUP);
    }
}

/* Slipstream mod: tailgating a car charges boost. */
static void update_slipstream(void) {
    Car *p = &cars[PLAYER], *t;
    uint8_t j, rel;
    int16_t dx, dy;
    if (!PMOD(MOD_SLIPSTREAM) || p->state != CS_RACING || (frame_count & 1)) return;
    for (j = 1; j < MAX_CARS; j++) {
        t = &cars[j];
        if (t->state != CS_RACING) continue;
        dx = (int16_t)t->px - (int16_t)p->px;
        dy = (int16_t)t->py - (int16_t)p->py;
        if (iabs(dx) + iabs(dy) > MODS_SLIPSTREAM_RANGE) continue;
        rel = angle_to(dx, dy) - p->ang;
        if ((rel < 24 || rel > 232) && p->boost < p->boost_max) { p->boost++; return; }
    }
}

void weapons_update(void) BANKED {
    uint8_t k;
    Fx *f;
    update_shots();
    update_drops();
    update_pickups();
    update_slipstream();
    if (emp_t) {
        emp_t--;
        if (emp_t & 2) spr16(SPR_EMP, emp_x, emp_y, CELL_TILE(CELL_EMP), SPAL_PICKUP);
        else hide2(SPR_EMP);
    } else {
        hide2(SPR_EMP);
    }
    for (k = 0; k < MAX_FX; k++) {
        f = &fx[k];
        if (!f->t) { hide2(SPR_FX + k * 2); continue; }
        f->t--;
        if (f->big == FX_BOOM) {
            spr16(SPR_FX + k * 2, f->x, f->y, (f->t & 4) ? CELL_TILE(CELL_BOOM1) : CELL_TILE(CELL_BOOM2), SPAL_FX);
        } else {
            spr8(SPR_FX + k * 2, f->x, f->y, f->big ? STAR_TILE : SPARK_TILE,
                 f->big && (f->t & 2) ? SPAL_PICKUP : SPAL_FX);
            move_sprite(SPR_FX + k * 2 + 1, 0, 0);
        }
    }
}
