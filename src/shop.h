#ifndef SHOP_H
#define SHOP_H

#include "common.h"

void weapon_name(uint8_t id, char *out) BANKED;
enum { STATUS_COMPACT, STATUS_HUB, STATUS_PAUSE };
void car_status(uint8_t y, uint8_t mode) BANKED;
void draft_screen(void) BANKED;
void elite_reward(void) BANKED;
void pit_screen(void) BANKED;
void black_market_screen(void) BANKED;
void bust_screen(void) BANKED;

#endif
