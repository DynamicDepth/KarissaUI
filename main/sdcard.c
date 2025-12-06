/**
 * @file sdcard.c
 * @brief SD Card management implementation
 */

#include "sdcard.h"
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/sdmmc_host.h"
#include "driver/sdspi_host.h"
#include "driver/spi_common.h"
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>

static const char *TAG = "sdcard";

/* SD card configuration for Waveshare 7" display */
/* Using SPI mode for SD card */
#define PIN_NUM_MISO    GPIO_NUM_13
#define PIN_NUM_MOSI    GPIO_NUM_11
#define PIN_NUM_CLK     GPIO_NUM_12
#define PIN_NUM_CS      GPIO_NUM_10

#define SPI_DMA_CHAN    SPI_DMA_CH_AUTO

static bool s_card_mounted = false;
static sdmmc_card_t *s_card = NULL;

bool sdcard_init(void)
{
    if (s_card_mounted) {
        ESP_LOGW(TAG, "SD card already mounted");
        return true;
    }

    ESP_LOGI(TAG, "Initializing SD card");

    esp_err_t ret;

    /* SPI bus configuration */
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = PIN_NUM_MOSI,
        .miso_io_num = PIN_NUM_MISO,
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4000,
    };

    ret = spi_bus_initialize(SPI2_HOST, &bus_cfg, SPI_DMA_CHAN);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize SPI bus: %s", esp_err_to_name(ret));
        return false;
    }

    /* SD card mount configuration */
    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024
    };

    /* SD SPI device configuration */
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SPI2_HOST;

    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.gpio_cs = PIN_NUM_CS;
    slot_config.host_id = SPI2_HOST;

    ESP_LOGI(TAG, "Mounting SD card...");
    ret = esp_vfs_fat_sdspi_mount(SDCARD_MOUNT_POINT, &host, &slot_config,
                                   &mount_config, &s_card);

    if (ret != ESP_OK) {
        if (ret == ESP_FAIL) {
            ESP_LOGE(TAG, "Failed to mount filesystem. "
                     "If you want the card to be formatted, set format_if_mount_failed = true.");
        } else {
            ESP_LOGE(TAG, "Failed to initialize the card (%s). "
                     "Make sure SD card is inserted.", esp_err_to_name(ret));
        }
        spi_bus_free(SPI2_HOST);
        return false;
    }

    s_card_mounted = true;

    /* Print card info */
    sdmmc_card_print_info(stdout, s_card);

    /* Create required directories */
    sdcard_mkdir(BIBLE_PATH);
    sdcard_mkdir(STUDY_PATH);
    sdcard_mkdir(PROGRESS_PATH);
    sdcard_mkdir(CALENDAR_PATH);

    ESP_LOGI(TAG, "SD card mounted successfully");
    return true;
}

bool sdcard_is_mounted(void)
{
    return s_card_mounted;
}

uint64_t sdcard_get_free_space(void)
{
    if (!s_card_mounted) {
        return 0;
    }

    FATFS *fs;
    DWORD fre_clust;

    if (f_getfree(SDCARD_MOUNT_POINT, &fre_clust, &fs) != FR_OK) {
        ESP_LOGE(TAG, "Failed to get free space");
        return 0;
    }

    uint64_t free_bytes = (uint64_t)fre_clust * fs->csize * 512;
    return free_bytes;
}

bool sdcard_read_file(const char *path, char **buffer, size_t *size)
{
    if (!s_card_mounted || path == NULL || buffer == NULL) {
        return false;
    }

    FILE *f = fopen(path, "r");
    if (f == NULL) {
        ESP_LOGE(TAG, "Failed to open file: %s", path);
        return false;
    }

    /* Get file size */
    fseek(f, 0, SEEK_END);
    long file_size = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (file_size <= 0) {
        ESP_LOGE(TAG, "Invalid file size: %s", path);
        fclose(f);
        return false;
    }

    /* Allocate buffer */
    *buffer = malloc(file_size + 1);
    if (*buffer == NULL) {
        ESP_LOGE(TAG, "Failed to allocate memory for file: %s", path);
        fclose(f);
        return false;
    }

    /* Read file */
    size_t read_size = fread(*buffer, 1, file_size, f);
    fclose(f);

    if (read_size != (size_t)file_size) {
        ESP_LOGE(TAG, "Failed to read complete file: %s", path);
        free(*buffer);
        *buffer = NULL;
        return false;
    }

    (*buffer)[file_size] = '\0';
    if (size) {
        *size = file_size;
    }

    ESP_LOGI(TAG, "Read %ld bytes from %s", file_size, path);
    return true;
}

bool sdcard_write_file(const char *path, const char *buffer, size_t size)
{
    if (!s_card_mounted || path == NULL || buffer == NULL) {
        return false;
    }

    FILE *f = fopen(path, "w");
    if (f == NULL) {
        ESP_LOGE(TAG, "Failed to create file: %s", path);
        return false;
    }

    size_t written = fwrite(buffer, 1, size, f);
    fclose(f);

    if (written != size) {
        ESP_LOGE(TAG, "Failed to write complete file: %s", path);
        return false;
    }

    ESP_LOGI(TAG, "Wrote %zu bytes to %s", size, path);
    return true;
}

bool sdcard_file_exists(const char *path)
{
    if (!s_card_mounted || path == NULL) {
        return false;
    }

    struct stat st;
    return (stat(path, &st) == 0);
}

bool sdcard_mkdir(const char *path)
{
    if (!s_card_mounted || path == NULL) {
        return false;
    }

    struct stat st;
    if (stat(path, &st) == 0) {
        /* Directory exists */
        return true;
    }

    if (mkdir(path, 0755) != 0) {
        ESP_LOGE(TAG, "Failed to create directory: %s", path);
        return false;
    }

    ESP_LOGI(TAG, "Created directory: %s", path);
    return true;
}

void sdcard_deinit(void)
{
    if (s_card_mounted) {
        esp_vfs_fat_sdcard_unmount(SDCARD_MOUNT_POINT, s_card);
        spi_bus_free(SPI2_HOST);
        s_card_mounted = false;
        s_card = NULL;
        ESP_LOGI(TAG, "SD card unmounted");
    }
}
