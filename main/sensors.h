/**
 * @file sensors.h
 * @brief Sensor data handling for Karissa UI
 */

#ifndef SENSORS_H
#define SENSORS_H

#include "karissa_types.h"

/**
 * @brief Initialize sensor subsystem
 * @note Starts UDP listener task for sensor data
 */
void sensors_init(void);

/**
 * @brief Get latest sensor data
 * @return Pointer to sensor data structure
 */
const sensor_data_t *sensors_get_data(void);

/**
 * @brief Check if sensor data is fresh (< 30 seconds old)
 * @return true if data is fresh
 */
bool sensors_is_data_fresh(void);

/**
 * @brief Request camera frame refresh
 * @note Camera URL: http://camera.local/jpg
 */
void sensors_request_camera_refresh(void);

/**
 * @brief Check if camera is connected
 * @return true if camera is reachable
 */
bool sensors_is_camera_connected(void);

/**
 * @brief Sensor task for RTOS
 * @param pvParameters Task parameters (unused)
 */
void sensors_task(void *pvParameters);

#endif /* SENSORS_H */
