/* Fixed ROM: one physics pass per active car, every simulation step. */
#include "race.h"
#include "music.h"

static int16_t approach(int16_t v, int16_t target, uint8_t shift) {
    int16_t d = target - v;
    if (d > 0) return v + ((d + (1 << shift) - 1) >> shift);
    if (d < 0) return v - (((-d) + (1 << shift) - 1) >> shift);
    return v;
}

static void pit_service(Car *c, uint8_t i) {
    uint8_t s;
    if (c->pit_tick) {
        c->pit_tick--;
        return;
    }
    c->pit_tick = 14;
    c->armor += 5;
    if (c->armor > c->armor_max) c->armor = c->armor_max;
    for (s = 0; s < 2; s++) {
        c->ammo[s] += 2;
        if (c->ammo[s] > c->ammo_max) c->ammo[s] = c->ammo_max;
    }
    if (i == PLAYER) sfx(SFX_PIT);
}

/* Steps a tap on turbo stays good for: through a spin, sludge or another boost. */
#define TURBO_WAIT 20
#define MAX_BOOST_T 120      /* boosts add up, to a point */
uint8_t turbo_ask;

/* A slide boost landed. Link another before the window closes and it grows.
   Returns how long it lasts. */
static uint8_t slide_boost(Car *c) {
    uint8_t gain = CAR_MINI_TURBO;
    if (slide_window && slide_chain < PERKS_CHAIN_MAX) slide_chain++;
    else if (!slide_window) slide_chain = 1;
    slide_window = PERKS_CHAIN_WINDOW;
    slide_event = 1;
    if (slide_chain > race_slides) race_slides = slide_chain;
    gain += (slide_chain - 1) * PERKS_CHAIN_BONUS;
    if (PMOD(MOD_LONGBURN)) gain <<= 1;
    c->boost += slide_chain * 4;
    if (c->boost > c->boost_max) c->boost = c->boost_max;
    sfx(SFX_BOOST);
    return gain;
}

void car_physics(uint8_t i) {
    Car *c = &cars[i];
    uint8_t need = i == PLAYER ? drift_need : CAR_DRIFT_CHARGE;
    uint8_t in = c->input, steer, a, turn = c->turn, shift = 2;
    uint8_t overdrive = i == PLAYER && PMOD(MOD_OVERDRIVE);
    uint8_t old = c->surf, wall = 0, ask = (in & J_UP) && !(c->prev_input & J_UP);
    int16_t top = c->top, tx, ty;
    uint16_t nx, ny, edge, cross;

    if (i == PLAYER) {
        if (ask) turbo_ask = TURBO_WAIT;
        else if (turbo_ask) turbo_ask--;
        ask = turbo_ask;
    }
    c->surf = surf_at(c->px, c->py);
    if (c->surf == SURF_PIT) {
        top >>= 1;
        pit_service(c, i);
    } else if (c->surf == SURF_SLOW) {
        top = (top * 9) >> 4;
        c->ang += (frame_count & 2) ? 3 : -3;
        if (i == PLAYER && old != SURF_SLOW) sfx(SFX_SKID);
    } else if (c->surf == SURF_ROUGH) {
        top -= top / 5;
        c->ang += (frame_count & 1) ? 2 : -2;
        if (i == PLAYER && (old != SURF_ROUGH || !(frame_count & 15))) sfx(SFX_RUMBLE);
    } else if (c->surf == SURF_HAZARD && old != SURF_HAZARD && !c->invuln) {
        damage_car(i, 2, NO_CAR);
        if (c->state == CS_WRECKED) return;
        if (c->emp < 30) c->emp = 30;
        c->boost_t = 0;
        if (i == PLAYER) { shake = 4; sfx(SFX_ZAP); }
    }
    if (c->surf != SURF_PIT) c->pit_tick = 0;
    if (c->emp) top -= top >> 2;
    if (c->spin) {
        c->spin--;
        c->ang += 18;
        in = 0;
        shift = 4;
    }

    steer = in & (J_LEFT | J_RIGHT);
    if (c->surf == SURF_PIT || c->surf == SURF_SLOW || c->spin) c->boost_t = c->drift = 0;
    if ((c->emp || c->surf == SURF_PIT || c->surf == SURF_SLOW || c->spin) && c->speed > top) {
        c->speed = top;
        c->vx = c->vy = 0;
        shift = 0;
    }
    if (c->surf == SURF_PIT || c->surf == SURF_SLOW || c->spin) {
        if (c->emp) c->emp--;
    } else {
        if (c->speed >= c->top - (c->top >> 2)) {
            /* Less steering lock at speed. Sustained steering loosens
               lateral grip but lets the nose rotate into the corner. */
            turn >>= 1;
            if (i == PLAYER) turn += (uint8_t)(tire_level + (frame_count & 3)) >> 2;
            if (steer && steer != (J_LEFT | J_RIGHT)) {
                if (steer != c->drift_dir) c->drift = 0;
                c->drift_dir = steer;
                if (c->drift < need) c->drift++;
                if (c->drift >= 3) {
                    shift = 3;
                    turn += overdrive ? 1 : 2;
                }
            } else {
                if (c->drift == need) {
                    if (i == PLAYER) c->boost_t += slide_boost(c);
                    else if (!c->boost_t) c->boost_t = CAR_MINI_TURBO;
                }
                c->drift = 0;
            }
        } else {
            c->drift = 0;
            if (i == PLAYER) turn += (uint8_t)(tire_level + (frame_count & 1)) >> 1;
        }
        if (c->surf == SURF_BOOST && old != SURF_BOOST) {
            if (c->boost_t < 30) c->boost_t = 30;
            c->speed = top + (top >> 1);
            if (i == PLAYER) sfx(SFX_BOOST);
        } else if (ask && c->boost >= BOOST_COST && (i == PLAYER || !c->boost_t)) {
            c->boost -= BOOST_COST;
            c->boost_t += 40;
            if (i == PLAYER) {
                turbo_ask = 0;
                sfx(SFX_BOOST);
                if (c->state == CS_RACING) race_turbo = 1;
            }
        }
        if (c->boost_t > MAX_BOOST_T) c->boost_t = MAX_BOOST_T;
        /* A shock slows you until you boost out of it. */
        if (c->boost_t && c->emp) {
            c->emp = 0;
            top = c->top;
        } else if (c->emp) c->emp--;
    }
    if (c->speed < 48) turn >>= 1;
    if (in & J_LEFT) c->ang -= turn;
    if (in & J_RIGHT) c->ang += turn;

    if (c->boost_t) {
        top += top >> 1;
        c->boost_t--;
        if (c->speed < top) c->speed += 10;
    } else if (in & J_A) {
        if (c->speed < top) c->speed += c->accel;
    } else {
        c->speed -= overdrive ? (CAR_COAST + 1) / 2 : CAR_COAST;
        if (c->speed < 0) c->speed = 0;
    }
    if (c->speed > top) c->speed = top;
    if (!(frame_count & (run.twist[run.race] == TW_TURBO ? 3 : 15)) && c->boost < c->boost_max) c->boost++;

    a = c->ang >> 3;
    tx = (sin32[a] * c->speed) >> 8;
    ty = -((sin32[a + 8] * c->speed) >> 8);
    if (run.twist[run.race] == TW_RAIN && shift == 2 && c->speed >= 120) shift = 3;
    c->vx = approach(c->vx, tx, shift);
    c->vy = approach(c->vy, ty, shift);

    /* Slide along walls, testing just the two leading corners per axis. */
    nx = c->x + c->vx;
    edge = (nx >> 4) + (c->vx > 0 ? 5 : -5);
    cross = c->y >> 4;
    if (((edge ^ (c->px + (c->vx > 0 ? 5 : -5))) & 0xfff0) &&
        (surf_at(edge, cross - 5) == SURF_SOLID || surf_at(edge, cross + 5) == SURF_SOLID)) {
        wall = 1;
        c->vx = -(c->vx >> 1);
    } else c->x = nx;
    ny = c->y + c->vy;
    edge = (ny >> 4) + (c->vy > 0 ? 5 : -5);
    cross = c->x >> 4;
    if (((edge ^ (c->py + (c->vy > 0 ? 5 : -5))) & 0xfff0) &&
        (surf_at(cross - 5, edge) == SURF_SOLID || surf_at(cross + 5, edge) == SURF_SOLID)) {
        wall = 1;
        c->vy = -(c->vy >> 1);
    } else c->y = ny;
    if (wall) {
        if (i == PLAYER && !c->bump_cd && c->speed > 60) { sfx(SFX_WALL); c->bump_cd = 12; }
        c->drift = c->boost_t = 0;
        if (i == PLAYER) slide_window = 0;
        c->speed -= c->speed >> 2;
    }
    c->prev_input = c->input;
}
