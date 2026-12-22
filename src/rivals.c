/* The other racers of the Torque Rivals league. */
#pragma bank 255

#include "common.h"
#include "race.h"

static const char * const names[NUM_RIVALS] = {
    "SABLE", "RAZOR", "JINX", "KAGE", "BLITZ", "ZERO"
};
static const RivalStats stats[NUM_RIVALS] = RIVALS_INIT;

void rival_stats(uint8_t id, RivalStats *out) BANKED {
    *out = stats[id];
}

void rival_name(uint8_t id, char *out) BANKED {
    str_copy(out, names[id]);
}

/* Sable races you all season, except while Zero holds her (races 8 and 9). */
void choose_rivals(void) BANKED {
    uint8_t i = 0, j, pick, dup;
    if (run.race == FINAL_RACE) race_rival[i++] = RIVAL_ZERO;
    if (run.race < 7 || run.race == FINAL_RACE) race_rival[i++] = RIVAL_SABLE;
    while (i < 3) {
        pick = RIVAL_RAZOR + rng_range(RIVAL_ZERO - RIVAL_RAZOR);
        dup = 0;
        for (j = 0; j < i; j++)
            if (race_rival[j] == pick) dup = 1;
        if (!dup) race_rival[i++] = pick;
    }
}
