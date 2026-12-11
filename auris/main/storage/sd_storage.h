#pragma once

#include <stdbool.h>
#include "esp_err.h"
#include "sdmmc_cmd.h"

// Real microSD card on its own SPI bus (SPI3), mounted at /sdcard.
//
// The player and the log daemon keep using /sdcard unchanged; this module
// replaces the old in-flash FAT image that used to live there.

#define SD_STORAGE_MOUNT_POINT "/sdcard"

// Mounts the card. Safe to call more than once: an already-mounted card is
// returned as ESP_OK without re-initialising the bus.
esp_err_t sd_storage_mount(void);

// Unmounts the card and releases the SPI bus. Safe to call when not mounted.
void sd_storage_unmount(void);

bool sd_storage_is_mounted(void);

// Card handle from the last successful mount, or NULL. Do not free it.
sdmmc_card_t *sd_storage_card(void);
