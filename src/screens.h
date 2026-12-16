#ifndef SCREENS_H
#define SCREENS_H

#include "common.h"

enum { TITLE_NEW, TITLE_CONTINUE, TITLE_RECORDS, TITLE_OPTIONS };
enum { RESULT_NEXT, RESULT_RETRY, RESULT_GAMEOVER, RESULT_WON };

uint8_t title_screen(void) BANKED;
uint8_t driver_select(void) BANKED;
void mutator_label(uint8_t id, uint8_t y) BANKED;
void route_screen(void) BANKED;
void hub_screen(void) BANKED;
void race_intro_screen(uint8_t track) BANKED;
uint8_t results_screen(uint8_t track) BANKED;
void records_screen(void) BANKED;
void options_screen(void) BANKED;
void driver_name(uint8_t d, char *out) BANKED;
void fmt_time(uint16_t frames, char *out) BANKED;
uint8_t menu_select(uint8_t x, uint8_t y, uint8_t count, uint8_t start) BANKED;

#endif
