/**
 * @file ui_screens.c
 * @brief Screen management and navigation implementation
 */

#include "ui_screens.h"
#include "ui_theme.h"
#include "bible.h"
#include "esp_log.h"

static const char *TAG = "ui_screens";

/* ========== Screen Objects ========== */
lv_obj_t *scr_home = NULL;
lv_obj_t *scr_tank = NULL;
lv_obj_t *scr_study = NULL;
lv_obj_t *scr_games = NULL;
lv_obj_t *scr_calendar = NULL;

/* ========== Global UI State ========== */
ui_state_t g_ui_state = {
    .current_screen = SCREEN_HOME,
    .previous_screen = SCREEN_HOME,
    .quiz = {
        .current_subject = SUBJECT_MATH,
        .current_question_index = 0,
        .correct_count = 0,
        .total_answered = 0
    },
    .bible_topic_filter = BIBLE_TOPIC_ALL,
    .bible_verse_index = 0,
    .current_game = GAME_CHECKERS,
    .calendar_month = 1,
    .calendar_year = 2025,
    .tank_sensors = {
        .temp_f = 0.0f,
        .humidity = 0.0f,
        .valid = false,
        .last_update_ms = 0
    },
    .camera_connected = false,
    .last_verse_change_ms = 0
};

void ui_screens_init(void)
{
    ESP_LOGI(TAG, "Initializing UI screens");

    /* Create all screens */
    ui_home_create();
    ui_tank_create();
    ui_study_create();
    ui_games_create();
    ui_calendar_create();

    /* Load home screen first */
    lv_scr_load(scr_home);
    g_ui_state.current_screen = SCREEN_HOME;

    ESP_LOGI(TAG, "UI screens initialized");
}

void ui_switch_screen(screen_t screen)
{
    lv_obj_t *target = NULL;

    switch (screen) {
        case SCREEN_HOME:
            target = scr_home;
            break;
        case SCREEN_TANK:
            target = scr_tank;
            break;
        case SCREEN_STUDY:
            target = scr_study;
            break;
        case SCREEN_GAMES:
            target = scr_games;
            break;
        case SCREEN_CALENDAR:
            target = scr_calendar;
            break;
        default:
            ESP_LOGW(TAG, "Unknown screen: %d", screen);
            return;
    }

    if (target != NULL) {
        g_ui_state.previous_screen = g_ui_state.current_screen;
        g_ui_state.current_screen = screen;
        lv_scr_load_anim(target, LV_SCR_LOAD_ANIM_FADE_IN, 200, 0, false);
        ESP_LOGI(TAG, "Switched to screen %d", screen);
    }
}

lv_obj_t *ui_create_dock(lv_obj_t *parent)
{
    /* Dock container at bottom */
    lv_obj_t *dock = lv_obj_create(parent);
    lv_obj_set_size(dock, KARISSA_LCD_H_RES - 40, 60);
    lv_obj_align(dock, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_set_style_bg_color(dock, lv_color_hex(0x16213E), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(dock, LV_OPA_90, LV_PART_MAIN);
    lv_obj_set_style_radius(dock, RADIUS_LARGE, LV_PART_MAIN);
    lv_obj_set_style_border_width(dock, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(dock, lv_color_hex(0x2A2A4A), LV_PART_MAIN);
    lv_obj_set_style_pad_all(dock, 5, LV_PART_MAIN);
    lv_obj_set_flex_flow(dock, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(dock, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(dock, LV_OBJ_FLAG_SCROLLABLE);

    /* Navigation buttons */
    ui_create_dock_button(dock, LV_SYMBOL_HOME, SCREEN_HOME);
    ui_create_dock_button(dock, LV_SYMBOL_EYE_OPEN, SCREEN_TANK);
    ui_create_dock_button(dock, LV_SYMBOL_EDIT, SCREEN_STUDY);
    ui_create_dock_button(dock, LV_SYMBOL_PLAY, SCREEN_GAMES);
    ui_create_dock_button(dock, LV_SYMBOL_LIST, SCREEN_CALENDAR);

    return dock;
}

lv_obj_t *ui_create_header(lv_obj_t *parent, const char *title)
{
    /* Header container */
    lv_obj_t *header = lv_obj_create(parent);
    lv_obj_set_size(header, KARISSA_LCD_H_RES, 70);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(header, lv_color_hex(0x16213E), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(header, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(header, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(header, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(header, PADDING_LARGE, LV_PART_MAIN);
    lv_obj_clear_flag(header, LV_OBJ_FLAG_SCROLLABLE);

    /* Robot-snake mascot icon (using gear symbol as placeholder) */
    lv_obj_t *icon = lv_label_create(header);
    lv_label_set_text(icon, LV_SYMBOL_SETTINGS);
    lv_obj_set_style_text_font(icon, FONT_SIZE_HEADER, 0);
    lv_obj_set_style_text_color(icon, COLOR_NEON_GREEN, 0);
    lv_obj_align(icon, LV_ALIGN_LEFT_MID, 10, 0);

    /* Title */
    lv_obj_t *lbl_title = lv_label_create(header);
    lv_label_set_text(lbl_title, title);
    lv_obj_add_style(lbl_title, &style_header, 0);
    lv_obj_align(lbl_title, LV_ALIGN_LEFT_MID, 60, 0);

    return header;
}
