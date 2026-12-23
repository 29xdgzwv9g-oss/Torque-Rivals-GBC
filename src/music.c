/*
 * hUGEDriver music plus the existing sound-effect table.
 *   Races: two music voices (pulse 1 + wave). Channels 2 and 4 stay muted
 *   so sound effects can use them.
 *   Title, menus, shop, rival/story, and the ending: all four voices.
 *   Four-voice songs briefly mute channels 2 and 4 while an effect plays,
 *   then pick up the channel 2 note the effect interrupted.
 *
 * Player code stays in HOME so it can switch a song bank and still return.
 * Each hUGEDriver song lives in its own ROM bank.
 */

#include <gb/gb.h>
#include "common.h"
#include "music.h"
#include "hUGEDriver.h"
#include "songs/song_title.h"
#include "songs/song_shop.h"
#include "songs/song_rival.h"
#include "songs/song_sable.h"
#include "songs/song_sable_warm.h"
#include "songs/song_race_bach.h"
#include "songs/song_race_mozart.h"
#include "songs/song_race_grieg.h"
#include "songs/song_zero.h"
#include "songs/song_ending.h"

BANKREF_EXTERN(chopin_op10_12_title)
BANKREF_EXTERN(kv331_tema_shop)
BANKREF_EXTERN(scriabin_op59_2_rival)
BANKREF_EXTERN(bizet_habanera_sable)
BANKREF_EXTERN(bizet_habanera_sable_warm)
BANKREF_EXTERN(race_loop_bach_v2)
BANKREF_EXTERN(race_loop_mozart_v2)
BANKREF_EXTERN(race_loop_grieg_v2)
BANKREF_EXTERN(appassionata_3_zero)
BANKREF_EXTERN(bwv_anh_115_menuet)

typedef struct {
    uint8_t ch;      /* 2 = tone, 4 = noise */
    uint8_t len;     /* frames */
    uint8_t env;     /* NRx2 envelope */
    uint8_t duty;    /* NR21 duty bits, or NR43 noise setting */
    uint16_t freq;
    int8_t slide;    /* tone: frequency change per frame */
} Sfx;

static const Sfx sfx_table[NUM_SFX] = {
    {2,  4, 0xA1, 0x80, 1800,   0},  /* MOVE */
    {2,  8, 0xC2, 0x80, 1700,  12},  /* OK */
    {2, 12, 0xA2, 0xC0, 1200, -10},  /* DENY */
    {2,  6, 0x91, 0x40, 1900, -30},  /* SHOOT */
    {4, 16, 0x93, 0x45,    0,   0},  /* MISSILE */
    {4,  8, 0xC1, 0x52,    0,   0},  /* HIT */
    {4, 40, 0xF4, 0x71,    0,   0},  /* EXPLODE */
    {2, 10, 0xB2, 0x80, 1600,  25},  /* PICKUP */
    {4, 30, 0xA5, 0x35,    0,   0},  /* BOOST */
    {2, 14, 0xC3, 0x80, 1750,   0},  /* BEEP */
    {2, 30, 0xF4, 0x80, 1900,   0},  /* GO */
    {2, 16, 0xC3, 0x80, 1780,   8},  /* LAP */
    {2, 30, 0xF5, 0x00, 2000, -40},  /* EMP */
    {2, 14, 0xD2, 0x80, 1850,   6},  /* BUY */
    {4,  6, 0x81, 0x10,    0,   0},  /* ZAP */
    {4,  4, 0x61, 0x60,    0,   0},  /* WALL */
    {4, 15, 0xA3, 0x36,    0,   0},  /* SKID */
    {4, 10, 0x92, 0x65,    0,   0},  /* RUMBLE */
    {2,  8, 0x92, 0x40, 1620,  36},  /* PIT */
    {2, 20, 0xF3, 0x40, 1640,  18},  /* LUCKY */
    {2, 26, 0xB4, 0x80, 1720,   7},  /* SIREN */
    {2, 24, 0xD4, 0x80, 1798,   4},  /* HEART */
};

/* hUGEDriver exports only its mute mask, so its other variables are read by
 * their distance from it (see "Playback variables" in lib/hUGEDriver.asm). */
#define DRIVER(offset)   ((&hUGE_mute_mask)[offset])
#define DRIVER_PATTERN2  (*(const uint8_t * volatile *)(&hUGE_mute_mask - 8))
#define DRIVER_TICK      DRIVER(2)
#define DRIVER_ROW       DRIVER(5)
#define DRIVER_PERIOD2_L DRIVER(23)
#define DRIVER_PERIOD2_H DRIVER(24)

/* The sound every converted song uses on channel 2 (its duty instrument 2). */
#define VOICE2_DUTY 0x40
#define VOICE2_ENV  0xF0

static uint8_t cur_song;
static uint8_t song_bank;
static uint8_t four_voice;
static uint8_t playing;
static uint8_t sfx_timer;
static uint8_t noise_timer;
static uint8_t voice2_on;     /* the song has a channel 2 note under the effect */
static int16_t sfx_freq;
static int8_t sfx_slide;

static void silence(void) {
    NR12_REG = 0; NR14_REG = 0x80;
    NR22_REG = 0; NR24_REG = 0x80;
    NR32_REG = 0;
    NR42_REG = 0; NR44_REG = 0x80;
}

static void apply_voice_mutes(void) {
    if (four_voice) {
        hUGE_mute_channel(HT_CH1, HT_CH_PLAY);
        hUGE_mute_channel(HT_CH2, sfx_timer ? HT_CH_MUTE : HT_CH_PLAY);
        hUGE_mute_channel(HT_CH3, HT_CH_PLAY);
        hUGE_mute_channel(HT_CH4, noise_timer ? HT_CH_MUTE : HT_CH_PLAY);
    } else {
        hUGE_mute_channel(HT_CH1, HT_CH_PLAY);
        hUGE_mute_channel(HT_CH2, HT_CH_MUTE);
        hUGE_mute_channel(HT_CH3, HT_CH_PLAY);
        hUGE_mute_channel(HT_CH4, HT_CH_MUTE);
    }
}

static const hUGESong_t *song_ptr(uint8_t song, uint8_t *bank, uint8_t *voices) {
    uint8_t track;
    *voices = 4;
    switch (song) {
    case SONG_TITLE:
        *bank = BANK(chopin_op10_12_title);
        return &chopin_op10_12_title;
    case SONG_SHOP:
        *bank = BANK(kv331_tema_shop);
        return &kv331_tema_shop;
    case SONG_RIVAL:
    case SONG_STORY:
        *bank = BANK(scriabin_op59_2_rival);
        return &scriabin_op59_2_rival;
    case SONG_SABLE:
        *bank = BANK(bizet_habanera_sable);
        return &bizet_habanera_sable;
    case SONG_SABLE_WARM:
        *bank = BANK(bizet_habanera_sable_warm);
        return &bizet_habanera_sable_warm;
    case SONG_ENDING:
        *bank = BANK(bwv_anh_115_menuet);
        return &bwv_anh_115_menuet;
    case SONG_ZERO:
        *voices = 2;
        *bank = BANK(appassionata_3_zero);
        return &appassionata_3_zero;
    case SONG_RACE:
        *voices = 2;
        /* AUTO gives each act its own theme. */
        track = save.race_song ? save.race_song - 1 : run.race < 3 ? 0 : run.race < 6 ? 1 : 2;
        if (track == 1) {
            *bank = BANK(race_loop_mozart_v2);
            return &race_loop_mozart_v2;
        }
        if (track == 2) {
            *bank = BANK(race_loop_grieg_v2);
            return &race_loop_grieg_v2;
        }
        *bank = BANK(race_loop_bach_v2);
        return &race_loop_bach_v2;
    default:
        *bank = 1;
        *voices = 2;
        return 0;
    }
}

void sound_init(void) {
    NR52_REG = 0x80;
    NR50_REG = 0x77;
    NR51_REG = 0xFF;
    cur_song = SONG_NONE;
    four_voice = 0;
    playing = 0;
    song_bank = 1;
    sfx_timer = 0;
    noise_timer = 0;
}

void music_stop(void) {
    CRITICAL {
        playing = 0;
        cur_song = SONG_NONE;
        four_voice = 0;
        silence();
    }
}

void music_play(uint8_t song) {
    const hUGESong_t *ptr;
    uint8_t bank, voices, prev;
    if (!save.music_on) {
        music_stop();
        return;
    }
    if (song == cur_song && playing) return;
    ptr = song_ptr(song, &bank, &voices);
    if (!ptr) {
        music_stop();
        return;
    }
    CRITICAL {
        silence();
        prev = CURRENT_BANK;
        SWITCH_ROM(bank);
        hUGE_init(ptr);
        SWITCH_ROM(prev);
        song_bank = bank;
        four_voice = (voices == 4);
        cur_song = song;
        playing = 1;
        sfx_timer = 0;
        noise_timer = 0;
        apply_voice_mutes();
    }
}

/* Freeze the song so music_resume carries on from the same note. */
void music_pause(void) {
    CRITICAL {
        playing = 0;
        silence();
    }
}

void music_resume(void) {
    if (cur_song != SONG_NONE) playing = 1;
}

/* Follow the muted channel 2 part, one row at a time: a new note starts it,
 * a note cut (effect E) ends it. Needs the song's bank. */
static void track_voice2(void) {
    const uint8_t *cell;
    if (DRIVER_TICK) return;
    cell = DRIVER_PATTERN2 + DRIVER_ROW * 3;
    if (cell[0] < LAST_NOTE) voice2_on = 1;
    else if ((cell[1] & 0x0F) == 0x0E) voice2_on = 0;
}

static void release_voice2(void) {
    hUGE_mute_channel(HT_CH2, HT_CH_PLAY);
    if (!voice2_on) return;
    NR21_REG = VOICE2_DUTY;
    NR22_REG = VOICE2_ENV;
    NR23_REG = DRIVER_PERIOD2_L;
    NR24_REG = 0x80 | DRIVER_PERIOD2_H;
}

static void sfx_update(void) {
    if (sfx_timer) {
        sfx_timer--;
        if (sfx_slide) {
            sfx_freq += sfx_slide;
            if (sfx_freq < 0) sfx_freq = 0;
            if (sfx_freq > 2047) sfx_freq = 2047;
            NR23_REG = (uint8_t)sfx_freq;
            NR24_REG = (uint8_t)(sfx_freq >> 8);
        }
        if (!sfx_timer) {
            NR22_REG = 0;
            if (playing && four_voice) release_voice2();
        }
    }
    if (noise_timer) {
        noise_timer--;
        if (!noise_timer) {
            NR42_REG = 0;
            if (playing && four_voice) hUGE_mute_channel(HT_CH4, HT_CH_PLAY);
        }
    }
}

void music_update(void) {
    uint8_t prev;
    if (playing && save.music_on) {
        prev = CURRENT_BANK;
        SWITCH_ROM(song_bank);
        if (sfx_timer && four_voice) track_voice2();
        hUGE_dosound();
        SWITCH_ROM(prev);
    }
    sfx_update();
}

void sfx(uint8_t id) {
    const Sfx *s = &sfx_table[id];
    if (!save.sfx_on) return;
    if (s->ch == 2) {
        CRITICAL {
            if (playing && four_voice) {
                if (!sfx_timer) voice2_on = NR52_REG & 2;
                hUGE_mute_channel(HT_CH2, HT_CH_MUTE);
            }
            sfx_freq = s->freq;
            sfx_slide = s->slide;
            sfx_timer = s->len;
            NR21_REG = s->duty;
            NR22_REG = s->env;
            NR23_REG = (uint8_t)s->freq;
            NR24_REG = 0x80 | (uint8_t)(s->freq >> 8);
        }
    } else {
        CRITICAL {
            if (playing && four_voice) hUGE_mute_channel(HT_CH4, HT_CH_MUTE);
            noise_timer = s->len;
            NR41_REG = 0;
            NR42_REG = s->env;
            NR43_REG = s->duty;
            NR44_REG = 0x80;
        }
    }
}
