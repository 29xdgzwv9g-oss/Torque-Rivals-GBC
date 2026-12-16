/* Rival and enforcer driving: follow the waypoints, aim weapons, get unstuck. */
#pragma bank 255

#include "common.h"
#include "track.h"
#include "race.h"

static int16_t iabs(int16_t v) { return v < 0 ? -v : v; }

/* Forward weapons need a target in front, dropped weapons need one behind. */
static uint8_t want_fire(uint8_t i) {
    Car *c = &cars[i], *t;
    uint8_t j, rel, front, rear;
    int16_t dx, dy, dist;
    /* Let the pack get rolling before the first volley. */
    if (race_frames < 60 || (rng() >> 1) >= c->aggr || c->state != CS_RACING || c->spin) return 0;
    front = c->ammo[FRONT] && !c->cooldown[FRONT];
    rear = c->ammo[REAR] && !c->cooldown[REAR];
    if (!front && !rear) return 0;
    /* Rotate target priority through the pack instead of always
       checking player zero first. Enforcers still hunt only you. */
    j = i == ENF ? PLAYER : ((frame_count >> 1) & 3);
    for (uint8_t k = 0; k < (i == ENF ? 1 : 4); k++, j = (j + 1) & 3) {
        t = &cars[j];
        if (j == i || t->state != CS_RACING || t->invuln) continue;
        dx = (int16_t)t->px - (int16_t)c->px;
        dy = (int16_t)t->py - (int16_t)c->py;
        dist = iabs(dx) + iabs(dy);
        if (dist > 135) continue;
        if (rear && c->weapon[REAR] == W_EMP && dist < 55) return J_DOWN;
        rel = angle_to(dx, dy) - c->ang;
        if (front && (rel < 17 || rel > 239 ||
            (c->weapon[FRONT] == W_MISSILE && (rel < 42 || rel > 214)))) return J_B;
        if (rear && c->weapon[REAR] != W_EMP && dist < 84 && rel > 88 && rel < 168)
            return J_DOWN;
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
    dx = tx - (int16_t)c->px;
    dy = ty - (int16_t)c->py;
    dist = iabs(dx) + iabs(dy);

    /* A wide checkpoint can register well before the apex. Aim back
       toward its center until we are close enough to turn safely. */
    if (nwp || c->passed) {
        uint8_t last = nwp ? nwp - 1 : wp_count - 1;
        int16_t lx = wp_x[last] - c->px, ly = wp_y[last] - c->py;
        if (iabs(lx) + iabs(ly) > 34 && (lx * (dx >> 3) + ly * (dy >> 3)) > 0) {
            tx = wp_x[last];
            ty = wp_y[last];
        }
    }

    /* enforcers hunt the player when close */
    if (i == ENF && cars[PLAYER].state == CS_RACING) {
        dx = (int16_t)cars[PLAYER].px - (int16_t)c->px;
        dy = (int16_t)cars[PLAYER].py - (int16_t)c->py;
        if (iabs(dx) + iabs(dy) < 150) {
            tx = cars[PLAYER].px;
            ty = cars[PLAYER].py;
        }
    }

    /* small per-car lane offset so rivals don't drive in a single file */
    tx += ((int8_t)(i * 37) & 15) - 8;
    ty += ((int8_t)(i * 53) & 15) - 8;

    desired = angle_to(tx - (int16_t)c->px, ty - (int16_t)c->py);
    diff = (int8_t)(desired - c->ang);
    if (diff > 5) in |= J_RIGHT;
    else if (diff < -5) in |= J_LEFT;
    if ((diff > 32 || diff < -32) && c->speed > 110) in &= ~J_A;

    if (c->boost >= BOOST_COST && diff > -8 && diff < 8 && dist > 110 && (rng() & 31) == 0)
        in |= J_UP;

    in |= want_fire(i);

    /* stuck against a wall: put the car back on the track */
    if (c->speed < 24) {
        if (++c->stuck > 48) {
            c->stuck = 0;
            car_respawn(i);
        }
    } else {
        c->stuck = 0;
    }
    c->input = in;
}
