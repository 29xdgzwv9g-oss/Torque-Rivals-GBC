#ifndef SCREENS_H
#define SCREENS_H

#include "common.h"

enum { TITLE_NEW, TITLE_PLUS, TITLE_CONTINUE, TITLE_HELP, TITLE_RECORDS, TITLE_OPTIONS, TITLE_IDLE };
enum { RESULT_NEXT, RESULT_RETRY, RESULT_WON, RESULT_GAMEOVER };

uint8_t title_screen(void) BANKED;
uint8_t ride_select(void) BANKED;
uint8_t plus_screen(void) BANKED;
void help_screen(void) BANKED;
void season_start(void) BANKED;
void race_intro_screen(void) BANKED;
uint8_t results_screen(void) BANKED;
void bet_text(char *out) BANKED;
void draw_strikes(uint8_t x, uint8_t y) BANKED;
uint8_t quit_screen(uint8_t racing) BANKED;   /* 0 = stay; sets quit_title */
void options_screen(void) BANKED;
uint8_t menu_select(uint8_t x, uint8_t y, uint8_t count, uint8_t start) BANKED;

#endif
