/* Battery-backed save RAM (8KB at 0xA000 on the MBC5 cart). */
#pragma bank 255

#include <string.h>
#include "common.h"
#include "save.h"

/* Use a separate slot so an older cartridge image still has its run. */
#define LEGACY ((uint8_t *)0xA000)
#define SRAM ((uint8_t *)0xA100)
#define SAVE_VERSION 3

/* Previous cartridge layout, before the race-track setting. */
typedef struct {
    uint8_t  magic[4];
    uint8_t  version;
    uint8_t  unlocked;
    uint8_t  endings;
    uint8_t  runs_played;
    uint8_t  runs_won;
    uint8_t  music_on;
    uint8_t  sfx_on;
    uint8_t  hard_unlocked;
    uint16_t best_lap[NUM_TRACKS];
    uint8_t  has_run;
    RunState run;
    uint8_t  checksum;
} SaveDataV2;

static uint8_t checksum(const uint8_t *p, uint16_t n) {
    uint8_t s = 0x5A;
    while (n--) s = (uint8_t)((s << 1) | (s >> 7)) ^ *p++;
    return s;
}

static void save_defaults(void) {
    memset(&save, 0, sizeof(SaveData));
    save.magic[0] = 'T'; save.magic[1] = 'R'; save.magic[2] = 'Q'; save.magic[3] = '1';
    save.version = SAVE_VERSION;
    save.unlocked = (1 << DRV_VANCE) | (1 << DRV_SABLE);
    save.music_on = 1;
    save.sfx_on = 1;
    save.race_track = 0;
}

void save_write(void) BANKED {
    save.checksum = checksum((const uint8_t *)&save, sizeof(SaveData) - 1);
    ENABLE_RAM;
    SWITCH_RAM(0);
    memcpy(SRAM, &save, sizeof(SaveData));
    DISABLE_RAM;
}

void save_load(void) BANKED {
    ENABLE_RAM;
    SWITCH_RAM(0);
    memcpy(&save, SRAM, sizeof(SaveData));
    DISABLE_RAM;
    if (save.magic[0] == 'T' && save.magic[1] == 'R' && save.magic[2] == 'Q' && save.magic[3] == '1' &&
        save.version == SAVE_VERSION &&
        save.checksum == checksum((const uint8_t *)&save, sizeof(SaveData) - 1)) {
        if (save.race_track > 2) save.race_track = 0;
        return;
    }
    {
        SaveDataV2 prev;
        ENABLE_RAM;
        SWITCH_RAM(0);
        memcpy(&prev, SRAM, sizeof(prev));
        DISABLE_RAM;
        if (prev.magic[0] == 'T' && prev.magic[1] == 'R' && prev.magic[2] == 'Q' && prev.magic[3] == '1' &&
            prev.version == 2 &&
            prev.checksum == checksum((const uint8_t *)&prev, sizeof(prev) - 1)) {
            memcpy(&save, &prev, sizeof(prev) - 1);
            save.version = SAVE_VERSION;
            save.race_track = 0;
            save_write();
            return;
        }
    }
    /* The first 30 bytes (through the nine lap records) have the
       same layout. Do not import legacy runs, endings or unlock bits. */
    {
        uint8_t old[55];
        ENABLE_RAM;
        SWITCH_RAM(0);
        memcpy(old, LEGACY, sizeof(old));
        DISABLE_RAM;
        save_defaults();
        if (!memcmp(old, save.magic, 4) && old[4] == 1 && old[54] == checksum(old, 54)) {
            memcpy(&save.runs_played, old + 7, 23);
        }
        save_write();
    }
}

void save_erase(void) BANKED {
    save_defaults();
    save_write();
}
