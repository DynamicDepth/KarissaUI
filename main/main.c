/**
 * @file main.c
 * @brief Karissa UI - Main entry point
 *
 * ESP32-S3 + Waveshare 7" RGB LCD (1024x600) + GT911 Touch
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "nvs_flash.h"

#include "lvgl.h"
#include "esp_lcd_touch_gt911.h"

#include "karissa_types.h"
#include "ui_theme.h"
#include "ui_screens.h"
#include "sdcard.h"
#include "content_loader.h"
#include "sensors.h"
#include "study_quiz.h"
#include "bible.h"
#include "calendar.h"

static const char *TAG = "karissa_main";

/* ==================== Display Configuration ==================== */
/* Waveshare 7" RGB LCD 1024x600 */
#define LCD_H_RES               1024
#define LCD_V_RES               600
#define LCD_PIXEL_CLOCK_HZ      (18 * 1000 * 1000)

/* RGB timing parameters for Waveshare 7" */
#define LCD_HSYNC_PULSE_WIDTH   10
#define LCD_HSYNC_BACK_PORCH    50
#define LCD_HSYNC_FRONT_PORCH   210
#define LCD_VSYNC_PULSE_WIDTH   10
#define LCD_VSYNC_BACK_PORCH    10
#define LCD_VSYNC_FRONT_PORCH   22

/* RGB data pins (directly from Waveshare schematic) */
#define LCD_PIN_HSYNC           GPIO_NUM_39
#define LCD_PIN_VSYNC           GPIO_NUM_40
#define LCD_PIN_DE              GPIO_NUM_41
#define LCD_PIN_PCLK            GPIO_NUM_42
#define LCD_PIN_DISP            GPIO_NUM_NC  /* Not connected or always on */
#define LCD_PIN_BL              GPIO_NUM_2   /* Backlight control */

/* RGB565 data pins */
#define LCD_PIN_DATA0           GPIO_NUM_15  /* B0 */
#define LCD_PIN_DATA1           GPIO_NUM_14  /* B1 */
#define LCD_PIN_DATA2           GPIO_NUM_13  /* B2 */
#define LCD_PIN_DATA3           GPIO_NUM_12  /* B3 */
#define LCD_PIN_DATA4           GPIO_NUM_11  /* B4 */
#define LCD_PIN_DATA5           GPIO_NUM_10  /* G0 */
#define LCD_PIN_DATA6           GPIO_NUM_9   /* G1 */
#define LCD_PIN_DATA7           GPIO_NUM_8   /* G2 */
#define LCD_PIN_DATA8           GPIO_NUM_7   /* G3 */
#define LCD_PIN_DATA9           GPIO_NUM_6   /* G4 */
#define LCD_PIN_DATA10          GPIO_NUM_5   /* G5 */
#define LCD_PIN_DATA11          GPIO_NUM_4   /* R0 */
#define LCD_PIN_DATA12          GPIO_NUM_3   /* R1 */
#define LCD_PIN_DATA13          GPIO_NUM_46  /* R2 */
#define LCD_PIN_DATA14          GPIO_NUM_45  /* R3 */
#define LCD_PIN_DATA15          GPIO_NUM_48  /* R4 */

/* Touch I2C configuration (GT911) */
#define TOUCH_I2C_NUM           I2C_NUM_0
#define TOUCH_I2C_SDA           GPIO_NUM_17
#define TOUCH_I2C_SCL           GPIO_NUM_18
#define TOUCH_I2C_FREQ_HZ       400000
#define TOUCH_RST_PIN           GPIO_NUM_38
#define TOUCH_INT_PIN           GPIO_NUM_16

/* LVGL configuration */
#define LVGL_TICK_PERIOD_MS     2
#define LVGL_TASK_STACK_SIZE    (8 * 1024)
#define LVGL_TASK_PRIORITY      5

/* ==================== Global Variables ==================== */
static esp_lcd_panel_handle_t lcd_panel = NULL;
static esp_lcd_touch_handle_t touch_handle = NULL;
static lv_disp_drv_t disp_drv;
static lv_indev_drv_t indev_drv;
static lv_disp_draw_buf_t draw_buf;
static SemaphoreHandle_t lvgl_mutex = NULL;

/* Frame buffers in PSRAM */
static void *buf1 = NULL;
static void *buf2 = NULL;

/* ==================== LVGL Callbacks ==================== */

static void lvgl_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_map)
{
    esp_lcd_panel_handle_t panel = (esp_lcd_panel_handle_t)drv->user_data;
    int x_start = area->x1;
    int y_start = area->y1;
    int x_end = area->x2 + 1;
    int y_end = area->y2 + 1;

    esp_lcd_panel_draw_bitmap(panel, x_start, y_start, x_end, y_end, color_map);
    lv_disp_flush_ready(drv);
}


static void lvgl_tick_cb(void *arg)
{
    (void)arg;
    lv_tick_inc(LVGL_TICK_PERIOD_MS);
}

/* ==================== Initialization Functions ==================== */

static void init_backlight(void)
{
    if (LCD_PIN_BL != GPIO_NUM_NC) {
        gpio_config_t bl_cfg = {
            .pin_bit_mask = (1ULL << LCD_PIN_BL),
            .mode = GPIO_MODE_OUTPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        gpio_config(&bl_cfg);
        gpio_set_level(LCD_PIN_BL, 1);  /* Turn on backlight */
    }
    ESP_LOGI(TAG, "Backlight initialized");
}

static esp_err_t init_lcd_panel(void)
{
    ESP_LOGI(TAG, "Initializing RGB LCD panel...");

    esp_lcd_rgb_panel_config_t panel_config = {
        .clk_src = LCD_CLK_SRC_DEFAULT,
        .timings = {
            .pclk_hz = LCD_PIXEL_CLOCK_HZ,
            .h_res = LCD_H_RES,
            .v_res = LCD_V_RES,
            .hsync_pulse_width = LCD_HSYNC_PULSE_WIDTH,
            .hsync_back_porch = LCD_HSYNC_BACK_PORCH,
            .hsync_front_porch = LCD_HSYNC_FRONT_PORCH,
            .vsync_pulse_width = LCD_VSYNC_PULSE_WIDTH,
            .vsync_back_porch = LCD_VSYNC_BACK_PORCH,
            .vsync_front_porch = LCD_VSYNC_FRONT_PORCH,
            .flags = {
                .pclk_active_neg = true,
            },
        },
        .data_width = 16,
        .bits_per_pixel = 16,
        .num_fbs = 1,
        .bounce_buffer_size_px = 0,
        .sram_trans_align = 8,
        .psram_trans_align = 64,
        .hsync_gpio_num = LCD_PIN_HSYNC,
        .vsync_gpio_num = LCD_PIN_VSYNC,
        .de_gpio_num = LCD_PIN_DE,
        .pclk_gpio_num = LCD_PIN_PCLK,
        .disp_gpio_num = LCD_PIN_DISP,
        .data_gpio_nums = {
            LCD_PIN_DATA0, LCD_PIN_DATA1, LCD_PIN_DATA2, LCD_PIN_DATA3,
            LCD_PIN_DATA4, LCD_PIN_DATA5, LCD_PIN_DATA6, LCD_PIN_DATA7,
            LCD_PIN_DATA8, LCD_PIN_DATA9, LCD_PIN_DATA10, LCD_PIN_DATA11,
            LCD_PIN_DATA12, LCD_PIN_DATA13, LCD_PIN_DATA14, LCD_PIN_DATA15,
        },
        .flags = {
            .fb_in_psram = true,
        },
    };

    ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&panel_config, &lcd_panel));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(lcd_panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(lcd_panel));

    ESP_LOGI(TAG, "RGB LCD panel initialized");
    return ESP_OK;
}

static esp_err_t init_touch(void)
{
    ESP_LOGI(TAG, "Initializing GT911 touch controller...");

    /* Initialize I2C for touch */
    i2c_config_t i2c_conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = TOUCH_I2C_SDA,
        .scl_io_num = TOUCH_I2C_SCL,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = TOUCH_I2C_FREQ_HZ,
    };
    ESP_ERROR_CHECK(i2c_param_config(TOUCH_I2C_NUM, &i2c_conf));
    ESP_ERROR_CHECK(i2c_driver_install(TOUCH_I2C_NUM, I2C_MODE_MASTER, 0, 0, 0));

    /* Configure touch panel */
    esp_lcd_panel_io_handle_t tp_io_handle = NULL;
    esp_lcd_panel_io_i2c_config_t tp_io_config = ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG();

    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c((esp_lcd_i2c_bus_handle_t)TOUCH_I2C_NUM,
                                              &tp_io_config, &tp_io_handle));

    esp_lcd_touch_config_t tp_cfg = {
        .x_max = LCD_H_RES,
        .y_max = LCD_V_RES,
        .rst_gpio_num = TOUCH_RST_PIN,
        .int_gpio_num = TOUCH_INT_PIN,
        .levels = {
            .reset = 0,
            .interrupt = 0,
        },
        .flags = {
            .swap_xy = 0,
            .mirror_x = 0,
            .mirror_y = 0,
        },
    };

    ESP_ERROR_CHECK(esp_lcd_touch_new_i2c_gt911(tp_io_handle, &tp_cfg, &touch_handle));

    ESP_LOGI(TAG, "GT911 touch controller initialized");
    return ESP_OK;
}

static esp_err_t init_lvgl(void)
{
    ESP_LOGI(TAG, "Initializing LVGL...");

    lv_init();

    /* Allocate draw buffers in PSRAM */
    size_t buf_size = LCD_H_RES * 100 * sizeof(lv_color_t);  /* 100 lines */

    buf1 = heap_caps_malloc(buf_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    buf2 = heap_caps_malloc(buf_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

    if (buf1 == NULL || buf2 == NULL) {
        ESP_LOGE(TAG, "Failed to allocate LVGL draw buffers");
        return ESP_ERR_NO_MEM;
    }

    ESP_LOGI(TAG, "LVGL buffers allocated: %zu bytes each in PSRAM", buf_size);

    lv_disp_draw_buf_init(&draw_buf, buf1, buf2, LCD_H_RES * 100);

    /* Initialize display driver */
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = LCD_H_RES;
    disp_drv.ver_res = LCD_V_RES;
    disp_drv.flush_cb = lvgl_flush_cb;
    disp_drv.draw_buf = &draw_buf;
    disp_drv.user_data = lcd_panel;
    disp_drv.full_refresh = false;
    lv_disp_drv_register(&disp_drv);

    /* Initialize input device driver (touch) */
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = lvgl_touch_read_cb;
    indev_drv.user_data = touch_handle;
    lv_indev_drv_register(&indev_drv);

    /* Create LVGL tick timer */
    const esp_timer_create_args_t tick_timer_args = {
        .callback = lvgl_tick_cb,
        .name = "lvgl_tick"
    };
    esp_timer_handle_t tick_timer = NULL;
    ESP_ERROR_CHECK(esp_timer_create(&tick_timer_args, &tick_timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(tick_timer, LVGL_TICK_PERIOD_MS * 1000));

    ESP_LOGI(TAG, "LVGL initialized");
    return ESP_OK;
}

/* ==================== LVGL Task ==================== */

static void lvgl_task(void *pvParameters)
{
    (void)pvParameters;

    ESP_LOGI(TAG, "LVGL task started");

    while (1) {
        if (xSemaphoreTake(lvgl_mutex, portMAX_DELAY) == pdTRUE) {
            uint32_t time_till_next = lv_timer_handler();
            xSemaphoreGive(lvgl_mutex);

            if (time_till_next > 10) {
                time_till_next = 10;
            }
            vTaskDelay(pdMS_TO_TICKS(time_till_next));
        }
    }
}

/* ==================== Main Application ==================== */

void app_main(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "    Karissa UI - Starting Up");
    ESP_LOGI(TAG, "========================================");

    /* Initialize NVS */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    /* Create LVGL mutex */
    lvgl_mutex = xSemaphoreCreateMutex();
    if (lvgl_mutex == NULL) {
        ESP_LOGE(TAG, "Failed to create LVGL mutex");
        return;
    }

    /* Print memory info */
    ESP_LOGI(TAG, "Free heap: %lu bytes", esp_get_free_heap_size());
    ESP_LOGI(TAG, "Free PSRAM: %lu bytes", heap_caps_get_free_size(MALLOC_CAP_SPIRAM));

    /* Initialize hardware */
    init_backlight();
    ESP_ERROR_CHECK(init_lcd_panel());
    ESP_ERROR_CHECK(init_touch());
    ESP_ERROR_CHECK(init_lvgl());

    /* Initialize SD card and content */
    if (sdcard_init()) {
        ESP_LOGI(TAG, "SD card mounted successfully");

        if (content_loader_init()) {
            ESP_LOGI(TAG, "Content loaded from SD card");
        } else {
            ESP_LOGW(TAG, "Using embedded content (SD card content not found)");
        }
    } else {
        ESP_LOGW(TAG, "SD card not available, using embedded content");
    }

    /* Initialize modules */
    quiz_init();
    bible_init();
    calendar_init();
    sensors_init();

    /* Create UI */
    if (xSemaphoreTake(lvgl_mutex, portMAX_DELAY) == pdTRUE) {
        ui_theme_init();
        ui_screens_init();
        xSemaphoreGive(lvgl_mutex);
    }

    /* Start LVGL task */
    xTaskCreatePinnedToCore(lvgl_task, "lvgl_task", LVGL_TASK_STACK_SIZE,
                            NULL, LVGL_TASK_PRIORITY, NULL, 1);

    /* Start sensor task */
    xTaskCreatePinnedToCore(sensors_task, "sensors_task", 4096,
                            NULL, 3, NULL, 0);

    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "    Karissa UI - Ready!");
    ESP_LOGI(TAG, "========================================");

    /* Main loop - just keep alive */
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
