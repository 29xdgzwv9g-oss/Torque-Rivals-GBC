/* Battery-backed save RAM (8KB at 0xA000 on the MBC5 cart). */
#pragma bank 255

#include <string.h>
#include "common.h"
#include "save.h"

/* Each save layout has its own slot, so an older cartridge image can still
   find its own data. */
#define SLOT_V1 ((uint8_t *)0xA000)
#define SLOT_V2 ((uint8_t *)0xA100)   /* versions 2 and 3 */
#define SLOT_V4 ((uint8_t *)0xA200)
#define SLOT_V5 ((uint8_t *)0xA300)
#define SLOT_V6 ((uint8_t *)0xA400)
#define SRAM    ((uint8_t *)0xA500)
#define SAVE_VERSION 7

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

/* Version 4 keeps everything up to its run: records, endings, unlocks. */
#define V4_KEEPS 51
#define V4_SIZE  98

/* Versions 5 and 6 only lack the last fields of each run (strikes, then a won
   part), so a season in progress carries on, with those at zero. */
#define V5_RUN   45
#define V6_RUN   46
#define OLD_RUN_AT 52
#define OLD_SIZE(run) (OLD_RUN_AT + 2 * (run) + 1)

static uint8_t load_old(const uint8_t *slot, uint8_t version, uint8_t run_size) {
    uint8_t old[OLD_SIZE(V6_RUN)], last = OLD_SIZE(run_size) - 1;
    read_sram(old, slot, last + 1);
    if (memcmp(old, "TRQ1", 4) || old[4] != version || old[last] != checksum(old, last)) return 0;
    memcpy(&save, old, OLD_RUN_AT + run_size);
    memcpy(&save.champ, old + OLD_RUN_AT + run_size, run_size);
    save.version = SAVE_VERSION;
    save_write();
    return 1;
}

/* Older saves keep play and win counts, sound settings, the win unlock and
   best laps: the same 23 bytes in every layout. Runs and endings from the
   old story do not carry over. */
#define SHARED_AT    7
#define SHARED_BYTES 23

void save_load(void) BANKED {
    uint8_t old[V4_SIZE], n;
    read_sram((uint8_t *)&save, SRAM, sizeof(SaveData));
    if (!memcmp(save.magic, "TRQ1", 4) && save.version == SAVE_VERSION &&
        save.checksum == checksum((const uint8_t *)&save, sizeof(SaveData) - 1)) return;
    save_defaults();
    if (load_old(SLOT_V6, 6, V6_RUN) || load_old(SLOT_V5, 5, V5_RUN)) return;
    read_sram(old, SLOT_V4, V4_SIZE);
    if (!memcmp(old, "TRQ1", 4) && old[4] == 4 && old[V4_SIZE - 1] == checksum(old, V4_SIZE - 1)) {
        memcpy(&save, old, V4_KEEPS);
        save.version = SAVE_VERSION;
        save_write();
        return;
    }
    read_sram(old, SLOT_V2, 64);
    n = old[4] == 3 ? 63 : 62;
    if (!memcmp(old, "TRQ1", 4) && (old[4] == 2 || old[4] == 3) && old[n] == checksum(old, n)) {
        memcpy(&save.runs_played, old + SHARED_AT, SHARED_BYTES);
        if (old[5] & 4) save.unlocked |= 1 << RIDE_VOLT;   /* Hex was unlocked */
    } else {
        read_sram(old, SLOT_V1, 55);
        if (!memcmp(old, "TRQ1", 4) && old[4] == 1 && old[54] == checksum(old, 54))
            memcpy(&save.runs_played, old + SHARED_AT, SHARED_BYTES);
    }
    save_write();
}

void save_erase(void) BANKED {
    save_defaults();
    save_write();
}
