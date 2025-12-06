/**
 * @file sdcard.h
 * @brief SD Card management for content loading and progress saving
 */

#ifndef SDCARD_H
#define SDCARD_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "karissa_types.h"

/* SD Card mount point */
#define SDCARD_MOUNT_POINT "/sdcard"

/* Content paths */
#define BIBLE_PATH          SDCARD_MOUNT_POINT "/bible"
#define STUDY_PATH          SDCARD_MOUNT_POINT "/study"
#define PROGRESS_PATH       SDCARD_MOUNT_POINT "/progress"
#define CALENDAR_PATH       SDCARD_MOUNT_POINT "/calendar"

/* File names */
#define BIBLE_INDEX_FILE    BIBLE_PATH "/index.json"
#define PROGRESS_FILE       PROGRESS_PATH "/karissa.json"
#define CALENDAR_FILE       CALENDAR_PATH "/events.json"

/**
 * @brief Initialize SD card
 * @return true if SD card mounted successfully
 */
bool sdcard_init(void);

/**
 * @brief Check if SD card is mounted
 * @return true if mounted
 */
bool sdcard_is_mounted(void);

/**
 * @brief Get free space on SD card in bytes
 * @return Free space in bytes, 0 if error
 */
uint64_t sdcard_get_free_space(void);

/**
 * @brief Read entire file into buffer
 * @param path File path
 * @param buffer Output buffer (will be allocated, caller must free)
 * @param size Output: file size
 * @return true if successful
 */
bool sdcard_read_file(const char *path, char **buffer, size_t *size);

/**
 * @brief Write buffer to file
 * @param path File path
 * @param buffer Data to write
 * @param size Data size
 * @return true if successful
 */
bool sdcard_write_file(const char *path, const char *buffer, size_t size);

/**
 * @brief Check if file exists
 * @param path File path
 * @return true if file exists
 */
bool sdcard_file_exists(const char *path);

/**
 * @brief Create directory if it doesn't exist
 * @param path Directory path
 * @return true if directory exists or was created
 */
bool sdcard_mkdir(const char *path);

/**
 * @brief Unmount SD card safely
 */
void sdcard_deinit(void);

#endif /* SDCARD_H */
