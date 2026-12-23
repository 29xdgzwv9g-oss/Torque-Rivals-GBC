#ifndef MUSIC_H
#define MUSIC_H

#include <gbdk/platform.h>
#include <stdint.h>

enum {
    SONG_NONE,
    SONG_TITLE,
    SONG_RACE,
    SONG_SHOP,
    SONG_ZERO,
    SONG_STORY,
    SONG_ENDING,
    SONG_RIVAL,
    SONG_SABLE,         /* her story scenes */
    SONG_SABLE_WARM,    /* the endings she is in: the major half only */
    SONG_BOSS = SONG_ZERO
};

enum {
    SFX_MOVE, SFX_OK, SFX_DENY, SFX_SHOOT, SFX_MISSILE, SFX_HIT, SFX_EXPLODE,
    SFX_PICKUP, SFX_BOOST, SFX_BEEP, SFX_GO, SFX_LAP, SFX_EMP, SFX_BUY,
    SFX_ZAP, SFX_WALL, SFX_SKID, SFX_RUMBLE, SFX_PIT, SFX_LUCKY, SFX_SIREN, SFX_HEART,
    NUM_SFX
};

void sound_init(void);
void music_play(uint8_t song);
void music_stop(void);
void music_pause(void);
void music_resume(void);
void music_update(void);
void sfx(uint8_t id);

#endif
