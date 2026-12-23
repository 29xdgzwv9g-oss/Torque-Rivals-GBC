#ifndef STORY_H
#define STORY_H

#include "common.h"

void story_intro(void) BANKED;
void story_event(void) BANKED;
void story_ending(void) BANKED;
void story_defeat(void) BANKED;
void duel_line(uint8_t id, char *out) BANKED;
void wreck_banter(uint8_t id, char *out) BANKED;
void race_tip(uint8_t y) BANKED;
void draw_hearts(uint8_t x, uint8_t y) BANKED;
void ending_name(uint8_t id, char *out) BANKED;

#endif
