/* Rival and enforcer driving: follow the waypoints, aim weapons, get unstuck. */
#pragma bank 255

#include "common.h"
#include "track.h"
#include "race.h"

static int16_t iabs(int16_t v) { return v < 0 ? -v : v; }

/* Forward weapons need a target in front, dropped weapons need one behind.
   Fair-play rules for shots at the player: the shooter must be on screen,
   only one car may shoot at a time, and an ally never does. */
static uint8_t want_fire(uint8_t i) {
    Car *c = &cars[i], *t;
    uint8_t j, k, rel, front, rear, hunter = i == ENF;
    int16_t dx, dy, dist;
    if (race_frames < 60 || c->state != CS_RACING || c->spin) return 0;
    /* The Enforcer only shoots after his siren, and never backwards. */
    if (hunter && (!siren || (frame_count & 127) < 40)) return 0;
    if ((rng() >> 1) >= c->aggr) return 0;
    front = c->ammo[FRONT] && !c->cooldown[FRONT];
    /* One live drop per car, with a long wait after it. */
    rear = !hunter && c->ammo[REAR] && !c->cooldown[REAR] &&
           (c->weapon[REAR] == W_EMP || !has_drop(i));
    if (!front && !rear) return 0;
    /* Rotate target priority through the pack instead of always
       checking player zero first. */
    j = hunter ? PLAYER : ((frame_count >> 1) & 3);
    for (k = 0; k < (hunter ? 1 : 4); k++, j = (j + 1) & 3) {
        t = &cars[j];
        if (j == i || t->state != CS_RACING || t->invuln) continue;
        if (j == PLAYER) {
            if (fair_cd || !car_on_screen(i)) continue;
            if (sable_ally && !hunter && race_rival[i - 1] == RIVAL_SABLE) continue;
        }
        dx = (int16_t)t->px - (int16_t)c->px;
        dy = (int16_t)t->py - (int16_t)c->py;
        dist = iabs(dx) + iabs(dy);
        if (dist > 135) continue;
        rel = angle_to(dx, dy) - c->ang;
        if (rear && c->weapon[REAR] == W_EMP && dist < 45) { rear = J_DOWN; goto fire; }
        if (front && (rel < 17 || rel > 239 ||
            (c->weapon[FRONT] == W_MISSILE && (rel < 42 || rel > 214)))) { rear = J_B; goto fire; }
        /* Leave room to see a slick and steer. */
        if (rear && c->weapon[REAR] != W_EMP && dist > 44 && dist < 110 && rel > 88 && rel < 168) {
            rear = J_DOWN;
            goto fire;
        }
    }
    return 0;
fire:
    if (j == PLAYER && !hunter) fair_cd = AI_FAIR_DELAY - run.race;
    return rear;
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

    /* The Enforcer chases from behind. Once you are behind him he keeps
       driving the course, slower, and leaves his back open. */
    if (i == ENF && !enf_ahead && cars[PLAYER].state == CS_RACING) {
        dx = (int16_t)cars[PLAYER].px - (int16_t)c->px;
        dy = (int16_t)cars[PLAYER].py - (int16_t)c->py;
        if (iabs(dx) + iabs(dy) < 150) {
            desired = angle_to(dx, dy) - c->ang;
            if (desired < 64 || desired > 192) {
                tx = cars[PLAYER].px;
                ty = cars[PLAYER].py;
            }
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
