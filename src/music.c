/*
 * Small music and sound-effect player.
 *   Music: channel 1 (lead, square) + channel 3 (bass, wave)
 *   Sound effects: channel 2 (tones) + channel 4 (noise), so they never cut the music.
 *   Ending song: all four channels (lead, harmony, bass, noise). Race and menu
 *   songs restore the two-voice setup so effects keep channels 2 and 4.
 *
 * A song is two sequences (lead, bass). A sequence is a list of
 * { pattern, transpose } entries that loops when it reaches { 0, 0 }.
 * A pattern is pairs of (note, length in frames), ended by END.
 * To write new music, add patterns below and list them in a sequence.
 */
#pragma bank 255

#include "common.h"
#include "music.h"

enum { nC, nCs, nD, nDs, nE, nF, nFs, nG, nGs, nA, nAs, nB };
#define N(n, o) ((n) + ((o) - 2) * 12 + 1)
#define R 0
#define END 0xFF

static const uint16_t note_freq[72] = {
    44,157,263,363,457,547,631,711,786,856,923,986,1046,1102,1155,1205,1253,1297,
    1339,1379,1417,1452,1486,1517,1547,1575,1602,1627,1650,1673,1694,1714,1732,1750,
    1767,1783,1798,1812,1825,1837,1849,1860,1871,1881,1890,1899,1907,1915,1923,1930,
    1936,1943,1949,1954,1959,1964,1969,1974,1978,1982,1985,1989,1992,1995,1998,2001,
    2004,2006,2009,2011,2013,2015
};

typedef struct { const uint8_t *pat; int8_t tr; } Seq;

/* ---------------------------------------------------------------- race
 * Three skip-fixed two-voice loops. Each sequence is one pattern that
 * restarts at {0,0}. Ordinary races pick one from Options; Zero Point
 * still uses the boss song.
 */
static const uint8_t bach_lead_pat[] = {
    R,60, N(nA,4),30, N(nAs,4),44, N(nA,4),15, N(nG,4),8, N(nAs,4),7, N(nA,4),15, R,60,
    N(nF,5),45, N(nE,5),15, N(nAs,4),15, N(nA,4),15, N(nE,5),14, N(nF,5),8, N(nG,5),7, N(nE,5),15,
    N(nD,5),15, R,30, N(nA,5),30, N(nAs,5),45, N(nA,5),15, N(nG,5),7, N(nAs,5),8, N(nA,5),15,
    N(nF,5),29, N(nE,5),15, N(nD,5),15, N(nA,5),30, N(nB,5),45, N(nC,6),7, N(nD,6),8, N(nC,6),7,
    N(nB,5),8, N(nC,6),15, N(nGs,5),30, N(nFs,5),15, N(nE,5),14, N(nC,6),45, N(nB,5),15, N(nF,5),15,
    N(nE,5),15, N(nB,5),15, N(nC,6),7, N(nD,6),8, N(nB,5),15, N(nA,5),15, N(nD,5),15, N(nC,5),15,
    N(nA,5),44, N(nGs,5),15, N(nF,5),15, N(nE,5),15, N(nGs,5),45, N(nA,5),15, N(nB,4),15, N(nA,4),15,
    N(nA,5),74, N(nB,5),15, N(nE,5),8, N(nA,5),7, N(nGs,5),15, N(nA,5),30, N(nB,4),15, N(nA,4),15,
    N(nC,6),45, N(nAs,5),15, N(nD,5),15, N(nE,5),7, N(nF,5),8, N(nAs,5),15, N(nC,6),7, N(nD,6),7,
    END };
static const uint8_t bach_bass_pat[] = {
    N(nD,3),15, N(nA,3),15, N(nF,3),15, N(nA,3),15, N(nD,3),15, N(nA,3),15, N(nG,3),15, N(nAs,3),14,
    N(nE,3),15, N(nG,3),15, N(nCs,3),15, N(nE,3),15, N(nD,3),15, N(nA,3),15, N(nF,3),15, N(nA,3),15,
    N(nD,3),15, N(nF,3),15, N(nG,3),15, N(nE,3),15, N(nCs,3),15, N(nE,3),15, N(nA,2),14, N(nCs,3),15,
    N(nD,3),15, N(nA,2),15, N(nF,2),15, N(nA,2),15, N(nD,2),15, N(nF,2),15, N(nG,2),15, N(nAs,2),15,
    N(nE,2),15, N(nG,2),15, N(nA,2),15, N(nA,3),15, N(nD,3),14, N(nA,3),15, N(nF,3),15, N(nA,3),15,
    N(nD,3),15, N(nG,3),15, N(nGs,2),15, N(nB,2),15, N(nE,2),15, N(nGs,2),15, N(nA,2),15, N(nD,3),15,
    N(nE,3),15, N(nB,3),15, N(nGs,3),15, N(nB,3),14, N(nA,3),15, N(nC,4),15, N(nD,4),15, N(nF,4),15,
    N(nB,3),15, N(nD,4),15, N(nG,3),15, N(nB,3),15, N(nC,4),15, N(nE,4),15, N(nA,3),15, N(nC,4),15,
    N(nF,3),15, N(nA,3),15, N(nB,3),14, N(nD,4),15, N(nGs,3),15, N(nB,3),15, N(nE,3),15, N(nE,4),15,
    N(nA,3),15, N(nC,4),15, N(nF,3),15, N(nA,3),15, N(nD,3),15, N(nB,2),15, N(nE,3),15, N(nD,3),15,
    N(nE,3),29, N(nE,2),30, N(nA,2),15, N(nE,3),15, N(nC,3),15, N(nE,3),15, N(nA,2),15, N(nC,3),15,
    N(nAs,2),15, N(nD,3),15, N(nG,2),15, N(nAs,2),15, N(nC,2),15, N(nC,3),14, END };
static const Seq race_lead[] = { {bach_lead_pat, 0}, {0, 0} };
static const Seq race_bass[] = { {bach_bass_pat, 0}, {0, 0} };

static const uint8_t mozart_lead_pat[] = {
    N(nC,5),15, R,15, N(nD,5),7, N(nC,5),8, N(nB,4),7, N(nC,5),8, N(nE,5),15, R,15,
    N(nF,5),7, N(nE,5),8, N(nDs,5),7, N(nE,5),7, N(nB,5),8, N(nA,5),7, N(nGs,5),8, N(nA,5),7,
    N(nB,5),8, N(nA,5),7, N(nGs,5),8, N(nA,5),7, N(nC,6),30, N(nA,5),15, N(nC,6),15, N(nB,5),15,
    N(nA,5),15, N(nG,5),15, N(nA,5),15, N(nB,5),15, N(nA,5),15, N(nG,5),14, N(nA,5),15, N(nB,5),15,
    N(nA,5),15, N(nG,5),15, N(nFs,5),15, N(nE,5),45, N(nF,5),15, N(nG,5),30, N(nA,5),7, N(nG,5),8,
    N(nF,5),7, N(nE,5),8, N(nD,5),29, N(nE,5),15, N(nF,5),15, N(nG,5),30, N(nA,5),8, N(nG,5),7,
    N(nF,5),8, N(nE,5),7, N(nD,5),30, N(nC,5),15, N(nD,5),15, N(nE,5),30, N(nF,5),7, N(nE,5),8,
    N(nD,5),7, N(nC,5),7, N(nB,4),30, N(nC,5),15, N(nD,5),15, N(nE,5),30, N(nF,5),8, N(nE,5),7,
    N(nD,5),7, N(nC,5),8, N(nB,4),37, N(nA,4),8, N(nGs,4),7, N(nA,4),8, END };
static const uint8_t mozart_bass_pat[] = {
    N(nA,3),15, N(nC,4),45, N(nA,3),15, N(nC,4),44, N(nA,3),15, N(nC,4),15, N(nA,3),15, N(nC,4),15,
    N(nA,3),15, N(nC,4),45, N(nE,3),15, N(nB,3),45, N(nE,3),15, N(nB,3),44, N(nE,3),15, N(nB,3),15,
    N(nB,2),15, N(nB,3),15, N(nE,3),30, R,30, N(nC,3),15, N(nC,4),15, N(nE,3),15, N(nE,4),15,
    N(nG,3),29, R,30, N(nC,3),15, N(nC,4),15, N(nE,3),15, N(nE,4),15, N(nG,3),30, R,30,
    N(nA,2),15, N(nA,3),15, N(nC,3),15, N(nC,4),14, N(nE,3),30, R,30, N(nA,2),15, N(nA,3),15,
    N(nC,3),15, N(nC,4),15, N(nE,3),60, END };
static const Seq mozart_lead[] = { {mozart_lead_pat, 0}, {0, 0} };
static const Seq mozart_bass[] = { {mozart_bass_pat, 0}, {0, 0} };

static const uint8_t grieg_lead_pat[] = {
    N(nB,4),6, R,7, N(nCs,5),6, R,7, N(nD,5),6, N(nFs,4),7, N(nE,5),6, N(nFs,4),4,
    R,3, N(nFs,5),6, R,7, N(nD,5),6, R,7, N(nFs,5),6, R,7, N(nB,5),6,
    R,7, N(nA,5),6, R,7, N(nFs,5),6, R,7, N(nD,5),6, N(nA,4),7, N(nFs,5),6,
    N(nA,4),4, R,3, N(nA,5),45, N(nD,5),4, R,3, N(nFs,4),6, R,7, N(nGs,4),6,
    R,7, N(nAs,4),6, N(nFs,4),7, N(nB,4),6, N(nFs,4),3, R,4, N(nCs,5),6, R,7,
    N(nAs,4),6, R,7, N(nCs,5),22, R,4, N(nD,5),6, R,7, N(nAs,4),6, R,7,
    N(nD,5),22, R,4, N(nCs,5),6, R,7, N(nAs,4),6, R,7, N(nCs,5),22, R,3,
    N(nFs,4),7, R,6, N(nGs,4),7, R,6, N(nAs,4),7, N(nFs,4),6, N(nB,4),7, N(nFs,4),3,
    R,3, N(nCs,5),7, R,6, N(nAs,4),7, R,6, N(nCs,5),23, R,3, N(nD,5),7,
    R,6, N(nAs,4),7, R,6, N(nD,5),23, R,3, N(nCs,5),46, N(nAs,4),3, R,3,
    N(nFs,5),7, R,6, N(nGs,5),7, R,6, N(nAs,5),7, R,6, N(nB,5),7, R,6,
    N(nCs,6),7, R,6, N(nAs,5),7, R,6, N(nCs,6),13, R,13, N(nD,6),7, R,6,
    N(nAs,5),7, R,6, N(nD,6),13, R,13, N(nCs,6),7, R,6, N(nAs,5),7, R,6,
    N(nCs,6),13, R,13, N(nFs,5),6, R,7, N(nGs,5),6, R,7, N(nAs,5),6, R,7,
    N(nB,5),6, R,7, N(nCs,6),6, R,7, N(nAs,5),6, R,7, N(nCs,6),13, R,13,
    N(nD,6),6, R,7, N(nAs,5),6, R,7, N(nD,6),13, R,13, N(nCs,6),45, N(nAs,5),3,
    R,2, END };
static const uint8_t grieg_bass_pat[] = {
    N(nB,2),13, R,13, N(nFs,2),6, N(nF,2),7, N(nFs,2),11, R,2, N(nB,2),13, R,13,
    N(nFs,2),6, N(nF,2),7, N(nFs,2),11, R,2, N(nD,2),13, R,13, N(nA,2),6, N(nGs,2),7,
    N(nA,2),11, R,2, N(nD,2),13, R,13, N(nA,2),6, N(nGs,2),7, N(nA,2),11, R,2,
    N(nFs,2),13, R,13, N(nCs,3),6, N(nC,3),7, N(nCs,3),11, R,2, N(nFs,2),13, R,13,
    N(nCs,3),6, N(nC,3),7, N(nCs,3),11, R,2, N(nD,2),13, R,13, N(nD,3),6, N(nCs,3),7,
    N(nD,3),11, R,2, N(nFs,2),13, R,13, N(nCs,3),6, N(nC,3),7, N(nCs,3),11, R,1,
    N(nFs,2),13, R,13, N(nCs,3),7, N(nC,3),6, N(nCs,3),12, R,1, N(nFs,2),13, R,13,
    N(nCs,3),7, N(nC,3),6, N(nCs,3),12, R,1, N(nD,2),13, R,13, N(nD,3),7, N(nCs,3),6,
    N(nD,3),12, R,1, N(nFs,2),13, R,13, N(nCs,3),7, N(nC,3),6, N(nCs,3),12, R,1,
    N(nFs,2),13, R,13, N(nCs,3),7, N(nC,3),6, N(nCs,3),12, R,1, N(nFs,2),13, R,13,
    N(nCs,3),7, N(nC,3),6, N(nCs,3),11, R,2, N(nD,2),13, R,13, N(nD,3),7, N(nCs,3),6,
    N(nD,3),11, R,2, N(nFs,2),13, R,13, N(nCs,3),7, N(nC,3),6, N(nCs,3),11, R,2,
    N(nFs,2),13, R,13, N(nCs,3),6, N(nC,3),7, N(nCs,3),11, R,2, N(nFs,2),13, R,13,
    N(nCs,3),6, N(nC,3),7, N(nCs,3),11, R,2, N(nD,2),13, R,13, N(nD,3),6, N(nCs,3),7,
    N(nD,3),11, R,2, N(nFs,2),13, R,13, N(nCs,3),6, N(nC,3),7, N(nCs,3),11, END };
static const Seq grieg_lead[] = { {grieg_lead_pat, 0}, {0, 0} };
static const Seq grieg_bass[] = { {grieg_bass_pat, 0}, {0, 0} };

static const Seq * const race_tracks[3][2] = {
    {race_lead, race_bass},
    {mozart_lead, mozart_bass},
    {grieg_lead, grieg_bass},
};

/* ---------------------------------------------------------------- title */
static const uint8_t t_arp[] = {
    N(nA,3),10, N(nE,4),10, N(nA,4),10, N(nC,5),10, N(nB,4),10, N(nA,4),10, N(nE,4),10, N(nC,4),10, END };
static const uint8_t t_mel[] = {
    N(nE,5),40, N(nD,5),20, N(nC,5),20, N(nB,4),40, N(nA,4),40,
    N(nC,5),40, N(nB,4),20, N(nG,4),20, N(nA,4),80, END };
static const uint8_t t_bass[] = { N(nA,2),40, N(nA,2),30, N(nE,2),10, END };
static const Seq title_lead[] = {
    {t_arp,0},{t_arp,-4},{t_arp,3},{t_arp,-2},{t_mel,0},{0,0} };
static const Seq title_bass[] = {
    {t_bass,0},{t_bass,-4},{t_bass,3},{t_bass,-2},
    {t_bass,0},{t_bass,-4},{t_bass,3},{t_bass,-2},{0,0} };

/* ---------------------------------------------------------------- shop */
static const uint8_t s_pat[] = {
    N(nC,5),9, N(nE,5),9, N(nG,5),9, N(nE,5),9, N(nB,4),9, N(nE,5),9, N(nG,5),9, N(nB,5),9, END };
static const uint8_t s_bass[] = { N(nC,3),27, N(nC,3),9, N(nG,2),27, N(nG,2),9, END };
static const Seq shop_lead[] = { {s_pat,0},{s_pat,-3},{s_pat,-7},{s_pat,-5},{0,0} };
static const Seq shop_bass[] = { {s_bass,0},{s_bass,-3},{s_bass,-7},{s_bass,-5},{0,0} };

/* ---------------------------------------------------------------- boss */
static const uint8_t b_arp[] = {
    N(nA,4),5, N(nA,5),5, N(nE,5),5, N(nA,4),5, N(nC,5),5, N(nA,5),5, N(nE,5),5, N(nC,5),5, END };
static const uint8_t b_bass[] = {
    N(nA,2),5, N(nA,3),5, N(nA,2),5, N(nA,3),5, N(nA,2),5, N(nA,3),5, N(nA,2),5, N(nA,3),5,
    N(nA,2),5, N(nA,3),5, N(nA,2),5, N(nA,3),5, N(nA,2),5, N(nA,3),5, N(nG,2),5, N(nG,3),5, END };
static const Seq boss_lead[] = {
    {b_arp,0},{b_arp,0},{b_arp,1},{b_arp,1},{b_arp,0},{b_arp,0},{b_arp,-1},{b_arp,-1},{0,0} };
static const Seq boss_bass[] = { {b_bass,0},{b_bass,1},{b_bass,0},{b_bass,-1},{0,0} };

static const Seq * const songs[][2] = {
    {0, 0},
    {title_lead, title_bass},
    {race_lead, race_bass},
    {shop_lead, shop_bass},
    {boss_lead, boss_bass},
    {title_lead, title_bass},
};

#include "ending_minuet.h"

/* ---------------------------------------------------------------- sfx */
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
};

typedef struct { const Seq *seq; const uint8_t *p; uint8_t idx; uint8_t wait; uint8_t note; } Chan;

static Chan chans[4];
static uint8_t cur_song;
static uint8_t four_voice;
static uint8_t sfx_timer;
static int16_t sfx_freq;
static int8_t sfx_slide;

static const uint8_t wave[16] = {
    0x02,0x46,0x8A,0xCE,0xFF,0xFE,0xED,0xDC,0xBA,0x98,0x76,0x54,0x32,0x10,0x01,0x12 };

void sound_init(void) BANKED {
    uint8_t i;
    NR52_REG = 0x80;
    NR50_REG = 0x77;
    NR51_REG = 0xFF;
    NR30_REG = 0x00;
    for (i = 0; i < 16; i++) (&AUD3WAVE[0])[i] = wave[i];
    NR30_REG = 0x80;
    cur_song = SONG_NONE;
    four_voice = 0;
}

static void silence(void) {
    NR12_REG = 0; NR14_REG = 0x80;
    NR32_REG = 0;
    if (four_voice) {
        NR22_REG = 0;
        NR42_REG = 0;
    }
}

static void start_chan(uint8_t c, const Seq *seq) {
    chans[c].seq = seq;
    chans[c].idx = 0;
    chans[c].p = seq[0].pat;
    chans[c].wait = 0;
    chans[c].note = 0;
}

/* music_update runs in the vblank interrupt, so state changes here are atomic. */
void music_stop(void) BANKED {
    CRITICAL {
        cur_song = SONG_NONE;
        silence();
        four_voice = 0;
    }
}

void music_play(uint8_t song) BANKED {
    uint8_t track;
    const Seq * const *seq;
    if (song == cur_song) return;
    CRITICAL {
        silence();
        if (four_voice && song != SONG_ENDING) {
            NR22_REG = 0;
            NR42_REG = 0;
        }
        four_voice = (song == SONG_ENDING);
        cur_song = song;
        if (song == SONG_ENDING) {
            start_chan(0, ending_lead);
            start_chan(1, ending_harm);
            start_chan(2, ending_bass);
            start_chan(3, ending_noise);
        } else if (song) {
            seq = songs[song];
            if (song == SONG_RACE) {
                track = save.race_track;
                if (track > 2) track = 0;
                seq = race_tracks[track];
            }
            start_chan(0, seq[0]);
            start_chan(1, seq[1]);
        }
    }
}

static void play_wave(uint8_t note) {
    uint16_t f;
    if (!note) { NR32_REG = 0; return; }
    f = note_freq[note - 1];
    NR30_REG = 0x80;
    NR32_REG = 0x20;
    NR33_REG = (uint8_t)f;
    NR34_REG = 0x80 | (uint8_t)(f >> 8);
}

static void play_note(uint8_t c, uint8_t note) {
    uint16_t f;
    if (!save.music_on) note = 0;
    if (!four_voice) {
        if (c == 0) {
            if (!note) { NR12_REG = 0; NR14_REG = 0x80; return; }
            f = note_freq[note - 1];
            NR10_REG = 0;
            NR11_REG = 0x80;
            NR12_REG = (cur_song == SONG_RACE || cur_song == SONG_BOSS) ? 0x72 : 0x84;
            NR13_REG = (uint8_t)f;
            NR14_REG = 0x80 | (uint8_t)(f >> 8);
        } else {
            play_wave(note);
        }
        return;
    }
    if (c == 0) {
        if (!note) { NR12_REG = 0; NR14_REG = 0x80; return; }
        f = note_freq[note - 1];
        NR10_REG = 0;
        NR11_REG = 0x80;
        NR12_REG = 0x84;
        NR13_REG = (uint8_t)f;
        NR14_REG = 0x80 | (uint8_t)(f >> 8);
    } else if (c == 1) {
        if (sfx_timer) return;
        if (!note) { NR22_REG = 0; NR24_REG = 0x80; return; }
        f = note_freq[note - 1];
        NR21_REG = 0x40;
        NR22_REG = 0x84;
        NR23_REG = (uint8_t)f;
        NR24_REG = 0x80 | (uint8_t)(f >> 8);
    } else if (c == 2) {
        play_wave(note);
    } else {
        if (!note) { NR42_REG = 0; return; }
        NR41_REG = 0;
        if (note == 1) { NR42_REG = 0x51; NR43_REG = 0x10; }
        else if (note == 2) { NR42_REG = 0x71; NR43_REG = 0x3A; }
        else { NR42_REG = 0x91; NR43_REG = 0x50; }
        NR44_REG = 0x80;
    }
}

static void sfx_update(void) {
    if (!sfx_timer) return;
    sfx_timer--;
    if (sfx_slide) {
        sfx_freq += sfx_slide;
        if (sfx_freq < 0) sfx_freq = 0;
        if (sfx_freq > 2047) sfx_freq = 2047;
        NR23_REG = (uint8_t)sfx_freq;
        NR24_REG = (uint8_t)(sfx_freq >> 8);
    }
    if (!sfx_timer) {
        if (sfx_slide) NR22_REG = 0;
        if (four_voice && cur_song) play_note(1, chans[1].note);
    }
}

void music_update(void) BANKED {
    uint8_t c, note, dur, voices;
    int8_t n;
    Chan *ch;
    if (cur_song) {
        voices = four_voice ? 4 : 2;
        for (c = 0; c < voices; c++) {
            ch = &chans[c];
            if (ch->wait) ch->wait--;
            if (ch->wait) continue;
            while (*ch->p == END) {
                ch->idx++;
                if (!ch->seq[ch->idx].pat) ch->idx = 0;
                ch->p = ch->seq[ch->idx].pat;
            }
            note = *ch->p++;
            dur = *ch->p++;
            ch->wait = dur;
            if (note && !(four_voice && c == 3)) {
                n = (int8_t)note + ch->seq[ch->idx].tr;
                if (n < 1) n = 1;
                if (n > 72) n = 72;
                note = (uint8_t)n;
            }
            ch->note = note;
            play_note(c, note);
        }
    }
    sfx_update();
}

void sfx(uint8_t id) BANKED {
    const Sfx *s = &sfx_table[id];
    if (!save.sfx_on) return;
    if (s->ch == 2) {
        CRITICAL {
            sfx_freq = s->freq;
            sfx_slide = s->slide;
            sfx_timer = s->len;
            NR21_REG = s->duty;
            NR22_REG = s->env;
            NR23_REG = (uint8_t)s->freq;
            NR24_REG = 0x80 | (uint8_t)(s->freq >> 8);
        }
    } else {
        NR41_REG = 0;
        NR42_REG = s->env;
        NR43_REG = s->duty;
        NR44_REG = 0x80;
    }
}
