/**
 * @file sensors.c
 * @brief Sensor data handling - PLACEHOLDER for BME280 UDP integration
 *
 * FUTURE INTEGRATION:
 * When your ESP32-C3 + BME280 sensor node is ready, it should send UDP JSON:
 *   {"temp_f": 77.1, "humidity": 59.8}
 *
 * This module will listen on UDP port 5000 for sensor data.
 * Camera stream expected at: http://camera.local/jpg (MJPEG)
 */

#include "sensors.h"
#include "ui_screens.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "sensors";

/* Sensor data storage */
static sensor_data_t s_sensor_data = {
    .temp_f = 0.0f,
    .humidity = 0.0f,
    .valid = false,
    .last_update_ms = 0
};

/* Configuration */
#define SENSOR_UDP_PORT         5000
#define SENSOR_TIMEOUT_MS       30000   /* Data stale after 30 seconds */
#define SENSOR_POLL_INTERVAL_MS 1000    /* Check for updates every second */

/* Enable this to use simulated data for UI testing */
#define USE_SIMULATED_DATA      1

#if USE_SIMULATED_DATA
/* Simulated sensor values for testing UI without hardware */
static float sim_temp = 78.5f;
static float sim_humidity = 55.0f;
static bool sim_rising = true;
#endif

/**
 * @brief Parse JSON sensor data from ESP32-C3
 * Expected format: {"temp_f": 77.1, "humidity": 59.8}
 *
 * PLACEHOLDER: Implement actual JSON parsing when sensor is ready
 */
__attribute__((unused)) static bool parse_sensor_json(const char *json, float *temp_f, float *humidity)
{
    /*
     * TODO: Implement JSON parsing when ESP32-C3 sensor node is ready
     *
     * Example implementation using cJSON:
     *
     * cJSON *root = cJSON_Parse(json);
     * if (root == NULL) return false;
     *
     * cJSON *temp = cJSON_GetObjectItem(root, "temp_f");
     * cJSON *hum = cJSON_GetObjectItem(root, "humidity");
     *
     * if (cJSON_IsNumber(temp) && cJSON_IsNumber(hum)) {
     *     *temp_f = (float)temp->valuedouble;
     *     *humidity = (float)hum->valuedouble;
     *     cJSON_Delete(root);
     *     return true;
     * }
     *
     * cJSON_Delete(root);
     * return false;
     */

    (void)json;
    (void)temp_f;
    (void)humidity;

    return false;
}

/**
 * @brief Initialize UDP socket for receiving sensor data
 *
 * PLACEHOLDER: Implement UDP listener when sensor is ready
 */
__attribute__((unused)) static bool init_udp_listener(void)
{
    /*
     * TODO: Implement UDP socket when ESP32-C3 sensor node is ready
     *
     * Example implementation:
     *
     * struct sockaddr_in dest_addr;
     * dest_addr.sin_addr.s_addr = htonl(INADDR_ANY);
     * dest_addr.sin_family = AF_INET;
     * dest_addr.sin_port = htons(SENSOR_UDP_PORT);
     *
     * int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
     * if (sock < 0) {
     *     ESP_LOGE(TAG, "Failed to create socket");
     *     return false;
     * }
     *
     * int err = bind(sock, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
     * if (err < 0) {
     *     ESP_LOGE(TAG, "Socket bind failed");
     *     close(sock);
     *     return false;
     * }
     *
     * // Set socket timeout
     * struct timeval timeout;
     * timeout.tv_sec = 1;
     * timeout.tv_usec = 0;
     * setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
     *
     * return true;
     */

    ESP_LOGW(TAG, "UDP listener not implemented - waiting for ESP32-C3 sensor node");
    return false;
}

/**
 * @brief Check for incoming UDP sensor data
 *
 * PLACEHOLDER: Implement UDP receive when sensor is ready
 */
__attribute__((unused)) static bool receive_sensor_data(float *temp_f, float *humidity)
{
    /*
     * TODO: Implement UDP receive when ESP32-C3 sensor node is ready
     *
     * Example implementation:
     *
     * char rx_buffer[128];
     * struct sockaddr_in source_addr;
     * socklen_t socklen = sizeof(source_addr);
     *
     * int len = recvfrom(sock, rx_buffer, sizeof(rx_buffer) - 1, 0,
     *                    (struct sockaddr *)&source_addr, &socklen);
     *
     * if (len > 0) {
     *     rx_buffer[len] = '\0';
     *     return parse_sensor_json(rx_buffer, temp_f, humidity);
     * }
     *
     * return false;
     */

    (void)temp_f;
    (void)humidity;

    return false;
}

#if USE_SIMULATED_DATA
/**
 * @brief Generate simulated sensor data for UI testing
 */
static void update_simulated_data(void)
{
    /* Simulate temperature fluctuation between 72-85°F */
    if (sim_rising) {
        sim_temp += 0.3f;
        sim_humidity += 0.5f;
        if (sim_temp >= 84.0f) {
            sim_rising = false;
        }
    } else {
        sim_temp -= 0.2f;
        sim_humidity -= 0.4f;
        if (sim_temp <= 73.0f) {
            sim_rising = true;
        }
    }

    /* Keep humidity in reasonable range */
    if (sim_humidity > 70.0f) sim_humidity = 70.0f;
    if (sim_humidity < 45.0f) sim_humidity = 45.0f;

    s_sensor_data.temp_f = sim_temp;
    s_sensor_data.humidity = sim_humidity;
    s_sensor_data.valid = true;
    s_sensor_data.last_update_ms = (uint32_t)(esp_timer_get_time() / 1000);
}
#endif

void sensors_init(void)
{
    ESP_LOGI(TAG, "Initializing sensor subsystem");

    s_sensor_data.valid = false;
    s_sensor_data.last_update_ms = 0;

#if USE_SIMULATED_DATA
    ESP_LOGW(TAG, "===========================================");
    ESP_LOGW(TAG, "USING SIMULATED SENSOR DATA FOR TESTING");
    ESP_LOGW(TAG, "Set USE_SIMULATED_DATA to 0 when ESP32-C3");
    ESP_LOGW(TAG, "sensor node is ready for real data");
    ESP_LOGW(TAG, "===========================================");
#else
    /* Initialize UDP listener for real sensor data */
    if (!init_udp_listener()) {
        ESP_LOGW(TAG, "Sensor listener not started - will retry");
    }
#endif

    ESP_LOGI(TAG, "Sensor subsystem initialized");
}

const sensor_data_t *sensors_get_data(void)
{
    return &s_sensor_data;
}

bool sensors_is_data_fresh(void)
{
    if (!s_sensor_data.valid) {
        return false;
    }

    uint32_t now_ms = (uint32_t)(esp_timer_get_time() / 1000);
    uint32_t age_ms = now_ms - s_sensor_data.last_update_ms;

    return (age_ms < SENSOR_TIMEOUT_MS);
}

void sensors_request_camera_refresh(void)
{
    /*
     * TODO: Implement camera frame fetch when camera is connected
     *
     * Camera URL: http://camera.local/jpg
     *
     * This would typically:
     * 1. Make HTTP GET request to camera URL
     * 2. Receive JPEG frame
     * 3. Decode and display in LVGL image widget
     *
     * For now, this is a placeholder that logs the request.
     */

    ESP_LOGI(TAG, "Camera refresh requested (not implemented)");
    ESP_LOGI(TAG, "Camera URL would be: http://camera.local/jpg");
}

bool sensors_is_camera_connected(void)
{
    /*
     * TODO: Implement camera connection check
     *
     * This would ping the camera URL to verify connectivity.
     * For now, always returns false.
     */

    return false;
}

void sensors_task(void *pvParameters)
{
    (void)pvParameters;

    ESP_LOGI(TAG, "Sensor task started");

    /* Wait for system to stabilize */
    vTaskDelay(pdMS_TO_TICKS(2000));

    while (1) {
#if USE_SIMULATED_DATA
        /* Update simulated sensor data */
        update_simulated_data();

        /* Update UI with new sensor data */
        ui_tank_update_sensors(&s_sensor_data);

        /* Slower updates for simulation */
        vTaskDelay(pdMS_TO_TICKS(3000));
#else
        /* Try to receive real sensor data from ESP32-C3 */
        float temp_f, humidity;

        if (receive_sensor_data(&temp_f, &humidity)) {
            s_sensor_data.temp_f = temp_f;
            s_sensor_data.humidity = humidity;
            s_sensor_data.valid = true;
            s_sensor_data.last_update_ms = (uint32_t)(esp_timer_get_time() / 1000);

            ESP_LOGI(TAG, "Received sensor data: %.1f°F, %.1f%%", temp_f, humidity);

            /* Update UI with new sensor data */
            ui_tank_update_sensors(&s_sensor_data);
        } else {
            /* Check if data has gone stale */
            if (s_sensor_data.valid && !sensors_is_data_fresh()) {
                ESP_LOGW(TAG, "Sensor data is stale");
                s_sensor_data.valid = false;
                ui_tank_update_sensors(&s_sensor_data);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(SENSOR_POLL_INTERVAL_MS));
#endif
    }
}

/*
 * =============================================================================
 * INTEGRATION NOTES FOR ESP32-C3 + BME280 SENSOR NODE
 * =============================================================================
 *
 * When your ESP32-C3 sensor node is ready, it should:
 *
 * 1. Connect to the same WiFi network as this ESP32-S3
 *
 * 2. Read BME280 sensor data periodically (every 5-10 seconds)
 *
 * 3. Send UDP packet to broadcast address on port 5000:
 *    - JSON format: {"temp_f": 77.1, "humidity": 59.8}
 *    - Temperature should be in Fahrenheit
 *    - Humidity should be percentage (0-100)
 *
 * 4. Example ESP32-C3 code snippet:
 *
 *    #include "lwip/sockets.h"
 *    #include "cJSON.h"
 *
 *    void send_sensor_data(float temp_f, float humidity) {
 *        cJSON *root = cJSON_CreateObject();
 *        cJSON_AddNumberToObject(root, "temp_f", temp_f);
 *        cJSON_AddNumberToObject(root, "humidity", humidity);
 *
 *        char *json_str = cJSON_PrintUnformatted(root);
 *
 *        struct sockaddr_in dest_addr;
 *        dest_addr.sin_addr.s_addr = inet_addr("255.255.255.255");
 *        dest_addr.sin_family = AF_INET;
 *        dest_addr.sin_port = htons(5000);
 *
 *        int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
 *        int broadcast = 1;
 *        setsockopt(sock, SOL_SOCKET, SO_BROADCAST, &broadcast, sizeof(broadcast));
 *
 *        sendto(sock, json_str, strlen(json_str), 0,
 *               (struct sockaddr *)&dest_addr, sizeof(dest_addr));
 *
 *        close(sock);
 *        cJSON_free(json_str);
 *        cJSON_Delete(root);
 *    }
 *
 * 5. To enable real sensor data on this device:
 *    - Set USE_SIMULATED_DATA to 0 at the top of this file
 *    - Rebuild and flash
 *
 * =============================================================================
 */
