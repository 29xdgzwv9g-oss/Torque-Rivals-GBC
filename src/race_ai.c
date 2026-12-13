/* Rival and enforcer driving: follow the waypoints, aim weapons, get unstuck. */
#pragma bank 255

#include "common.h"
#include "track.h"
#include "race.h"

static int16_t iabs(int16_t v) { return v < 0 ? -v : v; }

/* Forward weapons need a target in front, dropped weapons need one behind. */
static uint8_t want_fire(uint8_t i) {
    Car *c = &cars[i], *t;
    uint8_t j, w, rel;
    int16_t dx, dy, dist;
    w = c->weapon[c->wsel];
    if (w == NO_ITEM || !c->ammo[c->wsel] || c->cooldown) return 0;
    if (rng() >= c->aggr) return 0;
    for (j = 0; j < MAX_CARS; j++) {
        if (j == i) continue;
        if (i == ENF && j != PLAYER) continue;
        t = &cars[j];
        if (t->state != CS_RACING) continue;
        dx = (int16_t)(t->x >> 4) - (int16_t)(c->x >> 4);
        dy = (int16_t)(t->y >> 4) - (int16_t)(c->y >> 4);
        dist = iabs(dx) + iabs(dy);
        if (dist > 150) continue;
        rel = angle_to(dx, dy) - c->ang;
        switch (w) {
        case W_BLASTER: case W_MISSILE: case W_RAIL:
            if (dist < 130 && (rel < 14 || rel > 242)) return 1;
            if (w == W_MISSILE && dist < 100 && (rel < 40 || rel > 216)) return 1;
            break;
        case W_MINES: case W_OIL:
            if (dist < 70 && rel > 88 && rel < 168) return 1;
            break;
        case W_EMP:
            if (dist < 48) return 1;
            break;
        }
    }
    return 0;
}

void ai_update(uint8_t i) BANKED {
    Car *c = &cars[i];
    uint8_t in = J_A, nwp, desired;
    int8_t diff;
    int16_t tx, ty, dx, dy, dist;

    nwp = c->next_wp;
    tx = wp_x[nwp];
    ty = wp_y[nwp];
    dx = tx - (int16_t)(c->x >> 4);
    dy = ty - (int16_t)(c->y >> 4);
    dist = iabs(dx) + iabs(dy);

    /* start turning for the next corner early */
    if (dist < 64) {
        nwp = nwp + 1 < wp_count ? nwp + 1 : 0;
        tx = (tx + wp_x[nwp]) >> 1;
        ty = (ty + wp_y[nwp]) >> 1;
    }

    /* enforcers hunt the player when close */
    if (i == ENF && cars[PLAYER].state == CS_RACING) {
        dx = (int16_t)(cars[PLAYER].x >> 4) - (int16_t)(c->x >> 4);
        dy = (int16_t)(cars[PLAYER].y >> 4) - (int16_t)(c->y >> 4);
        if (iabs(dx) + iabs(dy) < 150) {
            tx = cars[PLAYER].x >> 4;
            ty = cars[PLAYER].y >> 4;
        }
    }

    /* small per-car lane offset so rivals don't drive in a single file */
    tx += ((int8_t)(i * 37) & 15) - 8;
    ty += ((int8_t)(i * 53) & 15) - 8;

    desired = angle_to(tx - (int16_t)(c->x >> 4), ty - (int16_t)(c->y >> 4));
    diff = (int8_t)(desired - c->ang);
    if (diff > 5) in |= J_RIGHT;
    else if (diff < -5) in |= J_LEFT;
    if ((diff > 56 || diff < -56) && c->speed > 70) in = (in & ~J_A) | J_DOWN;

    if (c->boost >= BOOST_COST && diff > -8 && diff < 8 && dist > 110 && (rng() & 31) == 0)
        in |= J_UP;

    if (want_fire(i)) in |= J_B;

    /* stuck against a wall: put the car back on the track */
    if (c->speed < 24) {
        if (++c->stuck > 100) {
            c->stuck = 0;
            car_respawn(i);
        }
    } else {
        c->stuck = 0;
    }
    c->input = in;
}
