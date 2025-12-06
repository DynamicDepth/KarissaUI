/**
 * @file ui_tank.c
 * @brief Snake Tank Dashboard screen implementation
 */

#include "ui_screens.h"
#include "ui_theme.h"
#include "study_quiz.h"
#include "esp_log.h"
#include <stdio.h>

static const char *TAG = "ui_tank";

/* UI Elements */
static lv_obj_t *lbl_temp = NULL;
static lv_obj_t *lbl_humidity = NULL;
static lv_obj_t *bar_temp = NULL;
static lv_obj_t *bar_humidity = NULL;
static lv_obj_t *lbl_temp_status = NULL;
static lv_obj_t *lbl_humidity_status = NULL;
static lv_obj_t *camera_placeholder = NULL;
static lv_obj_t *lbl_mini_quiz = NULL;
static lv_obj_t *btn_quiz_options[4] = {NULL};

/* Ideal ranges for ball python */
#define TEMP_MIN_IDEAL      75.0f
#define TEMP_MAX_IDEAL      85.0f
#define HUMIDITY_MIN_IDEAL  50.0f
#define HUMIDITY_MAX_IDEAL  70.0f

static void refresh_camera_cb(lv_event_t *e)
{
    (void)e;
    ESP_LOGI(TAG, "Camera refresh requested");
    /* Camera refresh would be handled by sensor task */
}

static void back_btn_cb(lv_event_t *e)
{
    (void)e;
    ui_switch_screen(SCREEN_HOME);
}

static void mini_quiz_answer_cb(lv_event_t *e)
{
    int answer = (int)(uintptr_t)lv_event_get_user_data(e);
    const quiz_question_t *q = quiz_get_current_question(SUBJECT_SCIENCE);
    if (q != NULL && answer == q->correct_index) {
        lv_obj_set_style_bg_color(btn_quiz_options[answer], COLOR_SUCCESS, LV_PART_MAIN);
    } else if (q != NULL) {
        lv_obj_set_style_bg_color(btn_quiz_options[answer], COLOR_DANGER, LV_PART_MAIN);
        lv_obj_set_style_bg_color(btn_quiz_options[q->correct_index], COLOR_SUCCESS, LV_PART_MAIN);
    }
}

static void load_mini_quiz(void)
{
    const quiz_question_t *q = quiz_get_random_question(SUBJECT_SCIENCE);
    if (q != NULL && lbl_mini_quiz != NULL) {
        lv_label_set_text(lbl_mini_quiz, q->question);
        for (int i = 0; i < 4; i++) {
            if (btn_quiz_options[i] != NULL) {
                lv_obj_t *label = lv_obj_get_child(btn_quiz_options[i], 0);
                if (label) {
                    lv_label_set_text(label, q->options[i]);
                }
                lv_obj_set_style_bg_color(btn_quiz_options[i], lv_color_hex(0x2A2A4A), LV_PART_MAIN);
            }
        }
    }
}

void ui_tank_update_sensors(const sensor_data_t *data)
{
    if (data == NULL || !data->valid) {
        if (lbl_temp) lv_label_set_text(lbl_temp, "--.- F");
        if (lbl_humidity) lv_label_set_text(lbl_humidity, "--.- %");
        if (lbl_temp_status) lv_label_set_text(lbl_temp_status, "No data");
        if (lbl_humidity_status) lv_label_set_text(lbl_humidity_status, "No data");
        return;
    }

    /* Update temperature */
    if (lbl_temp) {
        static char temp_buf[16];
        snprintf(temp_buf, sizeof(temp_buf), "%.1f F", data->temp_f);
        lv_label_set_text(lbl_temp, temp_buf);
    }

    if (bar_temp) {
        int32_t temp_pct = (int32_t)((data->temp_f - 60.0f) / 40.0f * 100.0f);
        if (temp_pct < 0) temp_pct = 0;
        if (temp_pct > 100) temp_pct = 100;
        lv_bar_set_value(bar_temp, temp_pct, LV_ANIM_ON);

        /* Color based on ideal range */
        lv_color_t color;
        if (data->temp_f >= TEMP_MIN_IDEAL && data->temp_f <= TEMP_MAX_IDEAL) {
            color = COLOR_SUCCESS;
        } else if (data->temp_f < TEMP_MIN_IDEAL - 5 || data->temp_f > TEMP_MAX_IDEAL + 5) {
            color = COLOR_DANGER;
        } else {
            color = COLOR_WARNING;
        }
        lv_obj_set_style_bg_color(bar_temp, color, LV_PART_INDICATOR);
    }

    if (lbl_temp_status) {
        const char *status;
        if (data->temp_f < TEMP_MIN_IDEAL) {
            status = "Too Cold!";
        } else if (data->temp_f > TEMP_MAX_IDEAL) {
            status = "Too Hot!";
        } else {
            status = "Perfect!";
        }
        lv_label_set_text(lbl_temp_status, status);
    }

    /* Update humidity */
    if (lbl_humidity) {
        static char hum_buf[16];
        snprintf(hum_buf, sizeof(hum_buf), "%.1f %%", data->humidity);
        lv_label_set_text(lbl_humidity, hum_buf);
    }

    if (bar_humidity) {
        lv_bar_set_value(bar_humidity, (int32_t)data->humidity, LV_ANIM_ON);

        lv_color_t color;
        if (data->humidity >= HUMIDITY_MIN_IDEAL && data->humidity <= HUMIDITY_MAX_IDEAL) {
            color = COLOR_SUCCESS;
        } else if (data->humidity < HUMIDITY_MIN_IDEAL - 10 || data->humidity > HUMIDITY_MAX_IDEAL + 10) {
            color = COLOR_DANGER;
        } else {
            color = COLOR_WARNING;
        }
        lv_obj_set_style_bg_color(bar_humidity, color, LV_PART_INDICATOR);
    }

    if (lbl_humidity_status) {
        const char *status;
        if (data->humidity < HUMIDITY_MIN_IDEAL) {
            status = "Too Dry!";
        } else if (data->humidity > HUMIDITY_MAX_IDEAL) {
            status = "Too Humid!";
        } else {
            status = "Perfect!";
        }
        lv_label_set_text(lbl_humidity_status, status);
    }
}

void ui_tank_create(void)
{
    ESP_LOGI(TAG, "Creating tank screen");

    scr_tank = lv_obj_create(NULL);
    lv_obj_add_style(scr_tank, &style_bg_main, LV_PART_MAIN);
    lv_obj_clear_flag(scr_tank, LV_OBJ_FLAG_SCROLLABLE);

    /* Header */
    ui_create_header(scr_tank, "Slinky's Snake Tank");

    /* Left panel - Sensor readings */
    lv_obj_t *left_panel = lv_obj_create(scr_tank);
    lv_obj_set_size(left_panel, 350, 350);
    lv_obj_align(left_panel, LV_ALIGN_TOP_LEFT, 20, 80);
    ui_apply_card_style(left_panel);
    lv_obj_clear_flag(left_panel, LV_OBJ_FLAG_SCROLLABLE);

    /* Temperature section */
    lv_obj_t *temp_icon = lv_label_create(left_panel);
    lv_label_set_text(temp_icon, LV_SYMBOL_CHARGE " Temperature");
    lv_obj_set_style_text_font(temp_icon, FONT_SIZE_BODY, 0);
    lv_obj_set_style_text_color(temp_icon, COLOR_NEON_GREEN, 0);
    lv_obj_align(temp_icon, LV_ALIGN_TOP_LEFT, 10, 10);

    lbl_temp = lv_label_create(left_panel);
    lv_label_set_text(lbl_temp, "--.- F");
    lv_obj_set_style_text_font(lbl_temp, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(lbl_temp, COLOR_WHITE, 0);
    lv_obj_align(lbl_temp, LV_ALIGN_TOP_LEFT, 10, 40);

    bar_temp = lv_bar_create(left_panel);
    lv_obj_set_size(bar_temp, 280, 20);
    lv_obj_align(bar_temp, LV_ALIGN_TOP_LEFT, 10, 80);
    lv_bar_set_range(bar_temp, 0, 100);
    lv_obj_add_style(bar_temp, &style_progress_bar, LV_PART_MAIN);
    lv_obj_add_style(bar_temp, &style_progress_indicator, LV_PART_INDICATOR);

    lbl_temp_status = lv_label_create(left_panel);
    lv_label_set_text(lbl_temp_status, "No data");
    lv_obj_set_style_text_font(lbl_temp_status, FONT_SIZE_SMALL, 0);
    lv_obj_set_style_text_color(lbl_temp_status, COLOR_TEXT_SECONDARY, 0);
    lv_obj_align(lbl_temp_status, LV_ALIGN_TOP_LEFT, 10, 105);

    /* Ideal range indicator */
    lv_obj_t *temp_range = lv_label_create(left_panel);
    lv_label_set_text(temp_range, "Ideal: 75-85 F");
    lv_obj_set_style_text_font(temp_range, FONT_SIZE_SMALL, 0);
    lv_obj_set_style_text_color(temp_range, lv_color_hex(0x888888), 0);
    lv_obj_align(temp_range, LV_ALIGN_TOP_RIGHT, -10, 105);

    /* Humidity section */
    lv_obj_t *hum_icon = lv_label_create(left_panel);
    lv_label_set_text(hum_icon, LV_SYMBOL_REFRESH " Humidity");
    lv_obj_set_style_text_font(hum_icon, FONT_SIZE_BODY, 0);
    lv_obj_set_style_text_color(hum_icon, COLOR_NEON_PINK, 0);
    lv_obj_align(hum_icon, LV_ALIGN_TOP_LEFT, 10, 145);

    lbl_humidity = lv_label_create(left_panel);
    lv_label_set_text(lbl_humidity, "--.- %");
    lv_obj_set_style_text_font(lbl_humidity, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(lbl_humidity, COLOR_WHITE, 0);
    lv_obj_align(lbl_humidity, LV_ALIGN_TOP_LEFT, 10, 175);

    bar_humidity = lv_bar_create(left_panel);
    lv_obj_set_size(bar_humidity, 280, 20);
    lv_obj_align(bar_humidity, LV_ALIGN_TOP_LEFT, 10, 215);
    lv_bar_set_range(bar_humidity, 0, 100);
    lv_obj_add_style(bar_humidity, &style_progress_bar, LV_PART_MAIN);
    lv_obj_add_style(bar_humidity, &style_progress_indicator, LV_PART_INDICATOR);

    lbl_humidity_status = lv_label_create(left_panel);
    lv_label_set_text(lbl_humidity_status, "No data");
    lv_obj_set_style_text_font(lbl_humidity_status, FONT_SIZE_SMALL, 0);
    lv_obj_set_style_text_color(lbl_humidity_status, COLOR_TEXT_SECONDARY, 0);
    lv_obj_align(lbl_humidity_status, LV_ALIGN_TOP_LEFT, 10, 240);

    lv_obj_t *hum_range = lv_label_create(left_panel);
    lv_label_set_text(hum_range, "Ideal: 50-70%");
    lv_obj_set_style_text_font(hum_range, FONT_SIZE_SMALL, 0);
    lv_obj_set_style_text_color(hum_range, lv_color_hex(0x888888), 0);
    lv_obj_align(hum_range, LV_ALIGN_TOP_RIGHT, -10, 240);

    /* Last updated */
    lv_obj_t *lbl_updated = lv_label_create(left_panel);
    lv_label_set_text(lbl_updated, "Waiting for sensor data...");
    lv_obj_set_style_text_font(lbl_updated, FONT_SIZE_SMALL, 0);
    lv_obj_set_style_text_color(lbl_updated, lv_color_hex(0x666666), 0);
    lv_obj_align(lbl_updated, LV_ALIGN_BOTTOM_LEFT, 10, -10);

    /* Right panel - Camera */
    lv_obj_t *right_panel = lv_obj_create(scr_tank);
    lv_obj_set_size(right_panel, 380, 250);
    lv_obj_align(right_panel, LV_ALIGN_TOP_RIGHT, -20, 80);
    ui_apply_card_style(right_panel);
    lv_obj_clear_flag(right_panel, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *cam_title = lv_label_create(right_panel);
    lv_label_set_text(cam_title, LV_SYMBOL_IMAGE " Camera View");
    lv_obj_set_style_text_font(cam_title, FONT_SIZE_BODY, 0);
    lv_obj_set_style_text_color(cam_title, COLOR_NEON_GREEN, 0);
    lv_obj_align(cam_title, LV_ALIGN_TOP_LEFT, 10, 5);

    camera_placeholder = lv_obj_create(right_panel);
    lv_obj_set_size(camera_placeholder, 340, 150);
    lv_obj_align(camera_placeholder, LV_ALIGN_TOP_MID, 0, 35);
    lv_obj_set_style_bg_color(camera_placeholder, lv_color_hex(0x0A0A15), LV_PART_MAIN);
    lv_obj_set_style_radius(camera_placeholder, RADIUS_SMALL, LV_PART_MAIN);
    lv_obj_set_style_border_width(camera_placeholder, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(camera_placeholder, lv_color_hex(0x2A2A4A), LV_PART_MAIN);
    lv_obj_clear_flag(camera_placeholder, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *cam_placeholder_txt = lv_label_create(camera_placeholder);
    lv_label_set_text(cam_placeholder_txt, "Camera feed placeholder\n(Connect camera to view)");
    lv_obj_set_style_text_color(cam_placeholder_txt, lv_color_hex(0x666666), 0);
    lv_obj_set_style_text_align(cam_placeholder_txt, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(cam_placeholder_txt);

    /* Camera buttons */
    lv_obj_t *btn_refresh = ui_create_styled_button(right_panel, "Refresh", true);
    lv_obj_set_size(btn_refresh, 100, 40);
    lv_obj_align(btn_refresh, LV_ALIGN_BOTTOM_LEFT, 10, -10);
    lv_obj_add_event_cb(btn_refresh, refresh_camera_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *btn_back = ui_create_styled_button(right_panel, "Back", false);
    lv_obj_set_size(btn_back, 100, 40);
    lv_obj_align(btn_back, LV_ALIGN_BOTTOM_RIGHT, -10, -10);
    lv_obj_add_event_cb(btn_back, back_btn_cb, LV_EVENT_CLICKED, NULL);

    /* Bottom panel - Mini quiz */
    lv_obj_t *quiz_panel = lv_obj_create(scr_tank);
    lv_obj_set_size(quiz_panel, 380, 170);
    lv_obj_align(quiz_panel, LV_ALIGN_BOTTOM_RIGHT, -20, -80);
    ui_apply_card_style(quiz_panel);
    lv_obj_clear_flag(quiz_panel, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *quiz_title = lv_label_create(quiz_panel);
    lv_label_set_text(quiz_title, LV_SYMBOL_EDIT " Science Mini-Quiz");
    lv_obj_set_style_text_font(quiz_title, FONT_SIZE_BODY, 0);
    lv_obj_set_style_text_color(quiz_title, COLOR_NEON_PINK, 0);
    lv_obj_align(quiz_title, LV_ALIGN_TOP_LEFT, 10, 5);

    lbl_mini_quiz = lv_label_create(quiz_panel);
    lv_label_set_text(lbl_mini_quiz, "Loading question...");
    lv_obj_set_width(lbl_mini_quiz, 340);
    lv_label_set_long_mode(lbl_mini_quiz, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(lbl_mini_quiz, FONT_SIZE_SMALL, 0);
    lv_obj_set_style_text_color(lbl_mini_quiz, COLOR_WHITE, 0);
    lv_obj_align(lbl_mini_quiz, LV_ALIGN_TOP_LEFT, 10, 30);

    /* Quiz option buttons */
    for (int i = 0; i < 4; i++) {
        btn_quiz_options[i] = lv_btn_create(quiz_panel);
        lv_obj_set_size(btn_quiz_options[i], 165, 35);
        lv_obj_set_style_bg_color(btn_quiz_options[i], lv_color_hex(0x2A2A4A), LV_PART_MAIN);
        lv_obj_set_style_radius(btn_quiz_options[i], RADIUS_SMALL, LV_PART_MAIN);

        int row = i / 2;
        int col = i % 2;
        lv_obj_align(btn_quiz_options[i], LV_ALIGN_TOP_LEFT, 10 + col * 175, 70 + row * 45);

        lv_obj_t *lbl = lv_label_create(btn_quiz_options[i]);
        lv_label_set_text(lbl, "...");
        lv_obj_set_style_text_font(lbl, FONT_SIZE_SMALL, 0);
        lv_obj_set_style_text_color(lbl, COLOR_WHITE, 0);
        lv_obj_center(lbl);

        lv_obj_add_event_cb(btn_quiz_options[i], mini_quiz_answer_cb, LV_EVENT_CLICKED,
                            (void *)(uintptr_t)i);
    }

    /* Load initial quiz */
    load_mini_quiz();

    /* Bottom dock */
    ui_create_dock(scr_tank);

    ESP_LOGI(TAG, "Tank screen created");
}
