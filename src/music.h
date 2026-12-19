#ifndef MUSIC_H
#define MUSIC_H

#include <gbdk/platform.h>
#include <stdint.h>

enum { SONG_NONE, SONG_TITLE, SONG_RACE, SONG_SHOP, SONG_BOSS, SONG_STORY, SONG_ENDING };

enum {
    SFX_MOVE, SFX_OK, SFX_DENY, SFX_SHOOT, SFX_MISSILE, SFX_HIT, SFX_EXPLODE,
    SFX_PICKUP, SFX_BOOST, SFX_BEEP, SFX_GO, SFX_LAP, SFX_EMP, SFX_BUY,
    SFX_ZAP, SFX_WALL, SFX_SKID, SFX_RUMBLE, SFX_PIT, NUM_SFX
};

void sound_init(void) BANKED;
void music_play(uint8_t song) BANKED;
void music_stop(void) BANKED;
void music_update(void) BANKED;
void sfx(uint8_t id) BANKED;

#endif
