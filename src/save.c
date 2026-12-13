/* Battery-backed save RAM (8KB at 0xA000 on the MBC5 cart). */
#pragma bank 255

#include <string.h>
#include "common.h"
#include "save.h"

#define SRAM ((uint8_t *)0xA000)
#define SAVE_VERSION 1

static uint8_t checksum(const uint8_t *p, uint16_t n) {
    uint8_t s = 0x5A;
    while (n--) s = (uint8_t)((s << 1) | (s >> 7)) ^ *p++;
    return s;
}

static void save_defaults(void) {
    memset(&save, 0, sizeof(SaveData));
    save.magic[0] = 'T'; save.magic[1] = 'R'; save.magic[2] = 'Q'; save.magic[3] = '1';
    save.version = SAVE_VERSION;
    save.unlocked = (1 << DRV_KAITO) | (1 << DRV_RIN);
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

void save_load(void) BANKED {
    ENABLE_RAM;
    SWITCH_RAM(0);
    memcpy(&save, SRAM, sizeof(SaveData));
    DISABLE_RAM;
    if (save.magic[0] != 'T' || save.magic[1] != 'R' || save.magic[2] != 'Q' || save.magic[3] != '1' ||
        save.version != SAVE_VERSION ||
        save.checksum != checksum((const uint8_t *)&save, sizeof(SaveData) - 1)) {
        save_defaults();
        save_write();
    }
}

void save_erase(void) BANKED {
    save_defaults();
    save_write();
}
