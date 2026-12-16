#ifndef STORY_H
#define STORY_H

#include "common.h"

void story_intro(void) BANKED;
void story_event(void) BANKED;
void story_ending(void) BANKED;
void story_defeat(void) BANKED;
void final_challenge(void) BANKED;
uint8_t event_speaker(void) BANKED;
void extraction_result(void) BANKED;
void wreck_banter(uint8_t id, char *out) BANKED;

#endif
