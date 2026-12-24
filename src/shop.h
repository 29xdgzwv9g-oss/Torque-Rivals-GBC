#ifndef SHOP_H
#define SHOP_H

#include "common.h"

void weapon_name(uint8_t id, char *out) BANKED;
void rival_weapons(uint8_t front, uint8_t rear, char *out) BANKED;
void car_sheet(uint8_t y) BANKED;
uint8_t free_slot(void) BANKED;         /* an empty mod slot, or NO_ITEM */
uint8_t my_car_screen(void) BANKED;     /* 1 = off to the title screen */
void dare_name(uint8_t dare, char *out) BANKED;
void mod_name(uint8_t id, char *out) BANKED;
void roll_dares(void) BANKED;
uint8_t dare_screen(void) BANKED;       /* 0 = back to the briefing */
void garage_screen(uint8_t again) BANKED;

#endif
