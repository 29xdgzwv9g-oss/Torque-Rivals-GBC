#ifndef SAVE_H
#define SAVE_H

#include "common.h"

void save_load(void) BANKED;
void save_write(void) BANKED;
void save_erase(void) BANKED;
/* The garage shelf, for a player who leaves for the title halfway through. */
void shelf_keep(const uint8_t *shelf) BANKED;
uint8_t shelf_kept(uint8_t *shelf) BANKED;     /* 0 = nothing kept for this visit */

#endif
