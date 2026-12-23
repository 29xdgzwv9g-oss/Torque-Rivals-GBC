/* Battery-backed save RAM (8KB at 0xA000 on the MBC5 cart). */
#pragma bank 255

#include <string.h>
#include "common.h"
#include "save.h"
#include "boards.h"

/* Each save layout has its own slot, so an older cartridge image can still
   find its own data. */
#define SLOT_V1 ((uint8_t *)0xA000)
#define SLOT_V2 ((uint8_t *)0xA100)   /* versions 2 and 3 */
#define SLOT_V4 ((uint8_t *)0xA200)
#define SLOT_V5 ((uint8_t *)0xA300)
#define SLOT_V6 ((uint8_t *)0xA400)
#define SLOT_V7 ((uint8_t *)0xA500)
#define SRAM    ((uint8_t *)0xA600)   /* the leaderboards start at 0xB000 */
#define SAVE_VERSION 8
#define SHELF_AT ((uint8_t *)0xA700)  /* four items, then which visit they belong to */
#define SHELF_BYTES 8

static uint8_t checksum(const uint8_t *p, uint16_t n) {
    uint8_t s = 0x5A;
    while (n--) s = (uint8_t)((s << 1) | (s >> 7)) ^ *p++;
    return s;
}

static void read_sram(uint8_t *dst, const uint8_t *src, uint8_t n) {
    ENABLE_RAM;
    SWITCH_RAM(0);
    memcpy(dst, src, n);
    DISABLE_RAM;
}

static void save_defaults(void) {
    memset(&save, 0, sizeof(SaveData));
    save.magic[0] = 'T'; save.magic[1] = 'R'; save.magic[2] = 'Q'; save.magic[3] = '1';
    save.version = SAVE_VERSION;
    save.unlocked = (1 << RIDE_CROSSFIRE) | (1 << RIDE_BRUTE) | (1 << RIDE_STILETTO);
    save.music_on = 1;
    save.sfx_on = 1;
}

void save_write(void) BANKED {
    save.checksum = checksum((const uint8_t *)&save, sizeof(SaveData) - 1);
    ENABLE_RAM;
    SWITCH_RAM(0);
    memcpy(SRAM, &save, sizeof(SaveData));
    DISABLE_RAM;
}

/* The seed changes after every race, so a shelf from another visit never fits. */
static void shelf_stamp(uint8_t *note) {
    note[4] = (uint8_t)run.seed;
    note[5] = (uint8_t)(run.seed >> 8);
    note[6] = run.race;
    note[7] = checksum(note, SHELF_BYTES - 1);
}

void shelf_keep(const uint8_t *shelf) BANKED {
    uint8_t note[SHELF_BYTES];
    memcpy(note, shelf, 4);
    shelf_stamp(note);
    ENABLE_RAM;
    SWITCH_RAM(0);
    memcpy(SHELF_AT, note, SHELF_BYTES);
    DISABLE_RAM;
}

uint8_t shelf_kept(uint8_t *shelf) BANKED {
    uint8_t note[SHELF_BYTES], now[SHELF_BYTES];
    read_sram(note, SHELF_AT, SHELF_BYTES);
    memcpy(now, note, 4);
    shelf_stamp(now);
    if (memcmp(note, now, SHELF_BYTES)) return 0;
    memcpy(shelf, note, 4);
    return 1;
}

/* Every older layout starts alike: counts and settings, best laps forward,
   then from version 4 best laps reversed and the best score. */
#define COUNTS_AT    7
#define COUNTS_BYTES 5
#define LAPS_AT      12
#define SCORE_AT     48
#define SONG_AT      50

static uint8_t valid(const uint8_t *old, uint8_t version, uint8_t last) {
    return !memcmp(old, "TRQ1", 4) && old[4] == version && old[last] == checksum(old, last);
}

static void keep_counts(const uint8_t *old) {
    memcpy(&save.runs_played, old + COUNTS_AT, COUNTS_BYTES);
}

static void keep_records(const uint8_t *old) {
    keep_counts(old);
    save.unlocked = old[5];
    save.endings = old[6];
    save.race_song = old[SONG_AT];
    boards_import(old + LAPS_AT, 2 * NUM_TRACKS, old[SCORE_AT] | ((uint16_t)old[SCORE_AT + 1] << 8));
}

/* Version 4 keeps everything but its run. */
#define V4_SIZE  98

/* Versions 5 to 7 only lack the last fields of each run (strikes, a won part,
   then the leaderboard counts), so a season in progress carries on. Its first
   races were never timed, so it cannot rank. */
#define V5_RUN   45
#define V6_RUN   46
#define V7_RUN   47
#define OLD_RUN_AT 52
#define OLD_SIZE(run) (OLD_RUN_AT + 2 * (run) + 1)

static uint8_t load_old(const uint8_t *slot, uint8_t version, uint8_t run_size) {
    uint8_t old[OLD_SIZE(V7_RUN)], last = OLD_SIZE(run_size) - 1;
    read_sram(old, slot, last + 1);
    if (!valid(old, version, last)) return 0;
    keep_records(old);
    save.has_run = old[OLD_RUN_AT - 1];
    memcpy(&save.run, old + OLD_RUN_AT, run_size);
    memcpy(&save.champ, old + OLD_RUN_AT + run_size, run_size);
    save.run.unranked = 1;
    save_write();
    return 1;
}

/* Versions 1 to 3 told another story: their runs and endings stay behind. */
void save_load(void) BANKED {
    uint8_t old[V4_SIZE], n;
    read_sram((uint8_t *)&save, SRAM, (uint8_t)sizeof(SaveData));
    if (valid((const uint8_t *)&save, SAVE_VERSION, (uint8_t)(sizeof(SaveData) - 1))) return;
    save_defaults();
    if (load_old(SLOT_V7, 7, V7_RUN) || load_old(SLOT_V6, 6, V6_RUN) || load_old(SLOT_V5, 5, V5_RUN)) return;
    read_sram(old, SLOT_V4, V4_SIZE);
    if (valid(old, 4, V4_SIZE - 1)) {
        keep_records(old);
        save_write();
        return;
    }
    read_sram(old, SLOT_V2, 64);
    n = old[4] == 3 ? 63 : 62;
    if (valid(old, 2, n) || valid(old, 3, n)) {
        if (old[5] & 4) save.unlocked |= 1 << RIDE_VOLT;   /* Hex was unlocked */
    } else {
        read_sram(old, SLOT_V1, 55);
        if (!valid(old, 1, 54)) { save_write(); return; }
    }
    keep_counts(old);
    boards_import(old + LAPS_AT, NUM_TRACKS, 0);
    save_write();
}

void save_erase(void) BANKED {
    save_defaults();
    save_write();
}
