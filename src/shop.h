#ifndef SHOP_H
#define SHOP_H

#include "common.h"

void weapon_name(uint8_t id, char *out) BANKED;
void mod_name(uint8_t id, char *out) BANKED;
void garage_screen(void) BANKED;
void black_market_screen(void) BANKED;
void bust_screen(void) BANKED;
uint8_t give_mod(uint8_t id) BANKED;
uint8_t random_common_mod(void) BANKED;

#endif
