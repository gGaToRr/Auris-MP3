#include "storage/sd_storage.h"

#include <stdio.h>

#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "driver/sdspi_host.h"
#include "driver/spi_master.h"

static const char *TAG = "SD_STORAGE";

// Dedicated SPI3 bus. The LCD owns SPI2 (GPIO12/11/10), so card traffic never
// competes with display transfers. These GPIOs are free on the ESP32-S3
// DevKitC-1 and avoid the octal PSRAM pins (33-37) and strapping pins
// (0, 3, 45, 46).
#define SD_SPI_HOST   SPI3_HOST
#define SD_PIN_CS     GPIO_NUM_4
#define SD_PIN_SCK    GPIO_NUM_40
#define SD_PIN_MOSI   GPIO_NUM_38
#define SD_PIN_MISO   GPIO_NUM_39

static sdmmc_card_t *s_card = NULL;
static bool s_bus_initialized = false;

esp_err_t sd_storage_mount(void)
{
    if (s_card) return ESP_OK;

    ESP_LOGI(TAG, "Initializing microSD on SPI3 (CS=%d SCK=%d MOSI=%d MISO=%d)",
             SD_PIN_CS, SD_PIN_SCK, SD_PIN_MOSI, SD_PIN_MISO);

    spi_bus_config_t bus_cfg = {
        .mosi_io_num = SD_PIN_MOSI,
        .miso_io_num = SD_PIN_MISO,
        .sclk_io_num = SD_PIN_SCK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096,
    };

    esp_err_t err = spi_bus_initialize(SD_SPI_HOST, &bus_cfg, SPI_DMA_CH_AUTO);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "SPI3 bus init failed: %s", esp_err_to_name(err));
        return err;
    }
    s_bus_initialized = true;

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SD_SPI_HOST;
    host.max_freq_khz = SDMMC_FREQ_DEFAULT;   // 20 MHz, the SDSPI maximum
    host.unaligned_multi_block_rw_max_chunk_size = 8;

    sdspi_device_config_t slot = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot.host_id = SD_SPI_HOST;
    slot.gpio_cs = SD_PIN_CS;

    // Never format automatically: the card holds the user's music.
    esp_vfs_fat_sdmmc_mount_config_t mount_cfg = {
        .format_if_mount_failed = false,
        .max_files = 8,
        .allocation_unit_size = 16 * 1024,
    };

    err = esp_vfs_fat_sdspi_mount(SD_STORAGE_MOUNT_POINT, &host, &slot,
                                  &mount_cfg, &s_card);
    if (err != ESP_OK) {
        s_card = NULL;
        if (err == ESP_FAIL) {
            ESP_LOGE(TAG, "Card found but no FAT filesystem could be mounted. "
                          "Format it as FAT32 (exFAT is not supported).");
        } else {
            ESP_LOGE(TAG, "No usable SD card (%s). Check wiring, 3.3 V supply "
                          "and pull-ups on CS/MOSI/MISO.",
                     esp_err_to_name(err));
        }
        spi_bus_free(SD_SPI_HOST);
        s_bus_initialized = false;
        return err;
    }

    ESP_LOGI(TAG, "SD card mounted at %s", SD_STORAGE_MOUNT_POINT);
    sdmmc_card_print_info(stdout, s_card);
    return ESP_OK;
}

void sd_storage_unmount(void)
{
    if (!s_card) return;

    esp_vfs_fat_sdcard_unmount(SD_STORAGE_MOUNT_POINT, s_card);
    s_card = NULL;

    if (s_bus_initialized) {
        spi_bus_free(SD_SPI_HOST);
        s_bus_initialized = false;
    }
    ESP_LOGI(TAG, "SD card unmounted");
}

bool sd_storage_is_mounted(void)
{
    return s_card != NULL;
}

sdmmc_card_t *sd_storage_card(void)
{
    return s_card;
}
