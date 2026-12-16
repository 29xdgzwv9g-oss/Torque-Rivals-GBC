#ifndef SHOP_H
#define SHOP_H

#include "common.h"

void weapon_name(uint8_t id, char *out) BANKED;
void mod_name(uint8_t id, char *out) BANKED;
enum { STATUS_GARAGE, STATUS_HUB, STATUS_PAUSE };
void car_status(uint8_t y, uint8_t mode) BANKED;
void garage_screen(void) BANKED;
void black_market_screen(void) BANKED;
void bust_screen(void) BANKED;
uint8_t give_mod(uint8_t id) BANKED;
uint8_t random_common_mod(void) BANKED;

#endif
