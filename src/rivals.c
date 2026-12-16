/* The rival racers of the Torque Rivals league. */
#pragma bank 255

#include "common.h"
#include "race.h"

static const char * const names[NUM_RIVALS] = {
    "VIPER", "NOVA", "RAZOR", "JINX", "KAGE", "BLITZ", "ZERO"
};

static const RivalStats stats[NUM_RIVALS] = RIVALS_INIT;

void rival_stats(uint8_t id, RivalStats *out) BANKED {
    *out = stats[id];
}

void rival_name(uint8_t id, char *out) BANKED {
    str_copy(out, names[id]);
}

void choose_rivals(uint8_t race) BANKED {
    uint8_t i, j, pick, dup;
    i = 0;
    if (race == FINAL_RACE) race_rival[i++] = RIVAL_ZERO;
    while (i < 3) {
        pick = rng_range(RIVAL_ZERO);
        dup = 0;
        for (j = 0; j < i; j++)
            if (race_rival[j] == pick) dup = 1;
        if (!dup) race_rival[i++] = pick;
    }
}
