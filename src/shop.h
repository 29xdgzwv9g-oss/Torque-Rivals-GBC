#ifndef SHOP_H
#define SHOP_H

#include "common.h"

void weapon_name(uint8_t id, char *out) BANKED;
void rival_weapons(uint8_t front, uint8_t rear, char *out) BANKED;
void car_sheet(uint8_t y) BANKED;
void my_car_screen(void) BANKED;
void garage_screen(uint8_t again) BANKED;

#endif
