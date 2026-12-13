#pragma bank 255

#include "common.h"
#include "race.h"

void damage_car(uint8_t victim, uint8_t dmg, uint8_t attacker) BANKED {
    Car *c = &cars[victim];
    (void)attacker;
    if (c->armor > dmg) c->armor -= dmg;
    else c->armor = 1;
}
