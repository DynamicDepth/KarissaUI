/**
 * @file ui_calendar.c
 * @brief Calendar screen implementation
 */

#include "ui_screens.h"
#include "ui_theme.h"
#include "calendar.h"
#include "esp_log.h"
#include <time.h>
#include <stdio.h>

static const char *TAG = "ui_calendar";

/* UI Elements */
static lv_obj_t *lbl_month_year = NULL;
static lv_obj_t *calendar_grid = NULL;
static lv_obj_t *day_cells[42] = {NULL};  /* 6 rows x 7 columns */
static lv_obj_t *event_panel = NULL;
static lv_obj_t *lbl_event_title = NULL;
static lv_obj_t *lbl_event_details = NULL;

static const char *day_names[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

static void update_calendar_display(void)
{
    uint8_t month = g_ui_state.calendar_month;
    uint16_t year = g_ui_state.calendar_year;

    /* Update header */
    if (lbl_month_year != NULL) {
        static char header_buf[32];
        snprintf(header_buf, sizeof(header_buf), "%s %d",
                 calendar_get_month_name(month), year);
        lv_label_set_text(lbl_month_year, header_buf);
    }

    /* Get calendar info */
    uint8_t days_in_month = calendar_get_days_in_month(month, year);
    uint8_t first_day = calendar_get_first_day_of_week(month, year);

    /* Get today's date */
    uint8_t today_day, today_month;
    uint16_t today_year;
    calendar_get_current_date(&today_day, &today_month, &today_year);

    /* Update day cells */
    for (int i = 0; i < 42; i++) {
        if (day_cells[i] == NULL) continue;

        lv_obj_t *cell = day_cells[i];
        int day_num = i - first_day + 1;

        /* Clear cell */
        lv_obj_clean(cell);

        if (day_num >= 1 && day_num <= days_in_month) {
            /* Valid day */
            bool is_today = (day_num == today_day && month == today_month && year == today_year);

            /* Style the cell */
            if (is_today) {
                lv_obj_add_style(cell, &style_calendar_today, LV_PART_MAIN);
                lv_obj_set_style_bg_color(cell, lv_color_hex(0x1A3A2A), LV_PART_MAIN);
            } else {
                lv_obj_remove_style(cell, &style_calendar_today, LV_PART_MAIN);
                lv_obj_add_style(cell, &style_calendar_cell, LV_PART_MAIN);
            }

            /* Day number */
            lv_obj_t *lbl_day = lv_label_create(cell);
            static char day_buf[4];
            snprintf(day_buf, sizeof(day_buf), "%d", day_num);
            lv_label_set_text(lbl_day, day_buf);
            lv_obj_set_style_text_font(lbl_day, is_today ? FONT_SIZE_TITLE : FONT_SIZE_BODY, 0);
            lv_obj_set_style_text_color(lbl_day, is_today ? COLOR_NEON_GREEN : COLOR_WHITE, 0);
            lv_obj_align(lbl_day, LV_ALIGN_TOP_MID, 0, 5);

            /* Check for events */
            const calendar_event_t *events[3];
            uint8_t event_count = calendar_get_events(day_num, month, year, events, 3);

            if (event_count > 0) {
                /* Show event icon */
                lv_obj_t *event_icon = lv_label_create(cell);
                lv_label_set_text(event_icon, calendar_get_event_icon(events[0]->type));
                lv_obj_set_style_text_font(event_icon, FONT_SIZE_SMALL, 0);
                lv_obj_set_style_text_color(event_icon, COLOR_NEON_PINK, 0);
                lv_obj_align(event_icon, LV_ALIGN_BOTTOM_MID, 0, -5);
            }
        } else {
            /* Empty cell (day from prev/next month) */
            lv_obj_set_style_bg_opa(cell, LV_OPA_50, LV_PART_MAIN);
            lv_obj_set_style_bg_color(cell, lv_color_hex(0x0A0A15), LV_PART_MAIN);
        }
    }
}

static void prev_month_handler(lv_event_t *e)
{
    (void)e;

    if (g_ui_state.calendar_month == 1) {
        g_ui_state.calendar_month = 12;
        g_ui_state.calendar_year--;
    } else {
        g_ui_state.calendar_month--;
    }

    update_calendar_display();
}

static void next_month_handler(lv_event_t *e)
{
    (void)e;

    if (g_ui_state.calendar_month == 12) {
        g_ui_state.calendar_month = 1;
        g_ui_state.calendar_year++;
    } else {
        g_ui_state.calendar_month++;
    }

    update_calendar_display();
}

static void day_cell_click_handler(lv_event_t *e)
{
    int cell_idx = (int)(uintptr_t)lv_event_get_user_data(e);

    uint8_t first_day = calendar_get_first_day_of_week(g_ui_state.calendar_month,
                                                        g_ui_state.calendar_year);
    int day_num = cell_idx - first_day + 1;
    uint8_t days_in_month = calendar_get_days_in_month(g_ui_state.calendar_month,
                                                        g_ui_state.calendar_year);

    if (day_num < 1 || day_num > days_in_month) {
        return;  /* Invalid day */
    }

    /* Get events for this day */
    const calendar_event_t *events[5];
    uint8_t event_count = calendar_get_events(day_num, g_ui_state.calendar_month,
                                               g_ui_state.calendar_year, events, 5);

    /* Update event panel */
    if (lbl_event_title != NULL) {
        static char title_buf[64];
        snprintf(title_buf, sizeof(title_buf), "%s %d, %d",
                 calendar_get_month_name(g_ui_state.calendar_month),
                 day_num, g_ui_state.calendar_year);
        lv_label_set_text(lbl_event_title, title_buf);
    }

    if (lbl_event_details != NULL) {
        if (event_count == 0) {
            lv_label_set_text(lbl_event_details, "No events scheduled");
        } else {
            static char details_buf[256];
            details_buf[0] = '\0';

            for (int i = 0; i < event_count; i++) {
                char line[80];
                snprintf(line, sizeof(line), "%s %s\n",
                         calendar_get_event_icon(events[i]->type),
                         events[i]->description);
                strncat(details_buf, line, sizeof(details_buf) - strlen(details_buf) - 1);
            }

            lv_label_set_text(lbl_event_details, details_buf);
        }
    }

    /* Show event panel */
    if (event_panel != NULL) {
        lv_obj_clear_flag(event_panel, LV_OBJ_FLAG_HIDDEN);
    }
}

static void close_event_panel_handler(lv_event_t *e)
{
    (void)e;

    if (event_panel != NULL) {
        lv_obj_add_flag(event_panel, LV_OBJ_FLAG_HIDDEN);
    }
}

void ui_calendar_refresh(void)
{
    update_calendar_display();
}

void ui_calendar_create(void)
{
    ESP_LOGI(TAG, "Creating calendar screen");

    scr_calendar = lv_obj_create(NULL);
    lv_obj_add_style(scr_calendar, &style_bg_main, LV_PART_MAIN);
    lv_obj_clear_flag(scr_calendar, LV_OBJ_FLAG_SCROLLABLE);

    /* Header */
    ui_create_header(scr_calendar, "Calendar");

    /* Initialize calendar to current date */
    uint8_t day, month;
    uint16_t year;
    calendar_get_current_date(&day, &month, &year);
    g_ui_state.calendar_month = month;
    g_ui_state.calendar_year = year;

    /* Calendar container */
    lv_obj_t *cal_container = lv_obj_create(scr_calendar);
    lv_obj_set_size(cal_container, 700, 420);
    lv_obj_align(cal_container, LV_ALIGN_TOP_LEFT, 20, 80);
    ui_apply_card_style(cal_container);
    lv_obj_clear_flag(cal_container, LV_OBJ_FLAG_SCROLLABLE);

    /* Month/Year header with navigation */
    lv_obj_t *nav_container = lv_obj_create(cal_container);
    lv_obj_set_size(nav_container, LV_PCT(100), 50);
    lv_obj_align(nav_container, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_opa(nav_container, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(nav_container, 0, LV_PART_MAIN);
    lv_obj_clear_flag(nav_container, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *btn_prev = lv_btn_create(nav_container);
    lv_obj_set_size(btn_prev, 50, 40);
    lv_obj_align(btn_prev, LV_ALIGN_LEFT_MID, 10, 0);
    lv_obj_set_style_bg_color(btn_prev, lv_color_hex(0x2A2A4A), LV_PART_MAIN);
    lv_obj_set_style_radius(btn_prev, RADIUS_SMALL, LV_PART_MAIN);
    lv_obj_t *prev_lbl = lv_label_create(btn_prev);
    lv_label_set_text(prev_lbl, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_color(prev_lbl, COLOR_WHITE, 0);
    lv_obj_center(prev_lbl);
    lv_obj_add_event_cb(btn_prev, prev_month_handler, LV_EVENT_CLICKED, NULL);

    lbl_month_year = lv_label_create(nav_container);
    lv_label_set_text(lbl_month_year, "January 2025");
    lv_obj_set_style_text_font(lbl_month_year, FONT_SIZE_TITLE, 0);
    lv_obj_set_style_text_color(lbl_month_year, COLOR_WHITE, 0);
    lv_obj_align(lbl_month_year, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t *btn_next = lv_btn_create(nav_container);
    lv_obj_set_size(btn_next, 50, 40);
    lv_obj_align(btn_next, LV_ALIGN_RIGHT_MID, -10, 0);
    lv_obj_set_style_bg_color(btn_next, lv_color_hex(0x2A2A4A), LV_PART_MAIN);
    lv_obj_set_style_radius(btn_next, RADIUS_SMALL, LV_PART_MAIN);
    lv_obj_t *next_lbl = lv_label_create(btn_next);
    lv_label_set_text(next_lbl, LV_SYMBOL_RIGHT);
    lv_obj_set_style_text_color(next_lbl, COLOR_WHITE, 0);
    lv_obj_center(next_lbl);
    lv_obj_add_event_cb(btn_next, next_month_handler, LV_EVENT_CLICKED, NULL);

    /* Day name headers */
    lv_obj_t *day_header = lv_obj_create(cal_container);
    lv_obj_set_size(day_header, LV_PCT(98), 35);
    lv_obj_align(day_header, LV_ALIGN_TOP_MID, 0, 55);
    lv_obj_set_style_bg_opa(day_header, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(day_header, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(day_header, 0, LV_PART_MAIN);
    lv_obj_set_flex_flow(day_header, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(day_header, LV_FLEX_ALIGN_SPACE_EVENLY,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(day_header, LV_OBJ_FLAG_SCROLLABLE);

    for (int i = 0; i < 7; i++) {
        lv_obj_t *lbl = lv_label_create(day_header);
        lv_label_set_text(lbl, day_names[i]);
        lv_obj_set_style_text_font(lbl, FONT_SIZE_SMALL, 0);
        lv_obj_set_style_text_color(lbl, COLOR_TEXT_SECONDARY, 0);
        lv_obj_set_width(lbl, 85);
        lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
    }

    /* Calendar grid */
    calendar_grid = lv_obj_create(cal_container);
    lv_obj_set_size(calendar_grid, LV_PCT(98), 300);
    lv_obj_align(calendar_grid, LV_ALIGN_TOP_MID, 0, 95);
    lv_obj_set_style_bg_opa(calendar_grid, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(calendar_grid, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(calendar_grid, 2, LV_PART_MAIN);
    lv_obj_set_flex_flow(calendar_grid, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(calendar_grid, LV_FLEX_ALIGN_SPACE_EVENLY,
                          LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_clear_flag(calendar_grid, LV_OBJ_FLAG_SCROLLABLE);

    /* Create day cells (6 rows x 7 columns = 42 cells) */
    for (int i = 0; i < 42; i++) {
        lv_obj_t *cell = lv_obj_create(calendar_grid);
        lv_obj_set_size(cell, 85, 45);
        lv_obj_add_style(cell, &style_calendar_cell, LV_PART_MAIN);
        lv_obj_clear_flag(cell, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(cell, LV_OBJ_FLAG_CLICKABLE);

        lv_obj_add_event_cb(cell, day_cell_click_handler, LV_EVENT_CLICKED,
                            (void *)(uintptr_t)i);

        day_cells[i] = cell;
    }

    /* Event details panel (right side) */
    event_panel = lv_obj_create(scr_calendar);
    lv_obj_set_size(event_panel, 250, 200);
    lv_obj_align(event_panel, LV_ALIGN_TOP_RIGHT, -20, 200);
    ui_apply_card_style(event_panel);
    lv_obj_clear_flag(event_panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(event_panel, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *close_btn = lv_btn_create(event_panel);
    lv_obj_set_size(close_btn, 30, 30);
    lv_obj_align(close_btn, LV_ALIGN_TOP_RIGHT, 0, -5);
    lv_obj_set_style_bg_opa(close_btn, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_t *close_lbl = lv_label_create(close_btn);
    lv_label_set_text(close_lbl, LV_SYMBOL_CLOSE);
    lv_obj_set_style_text_color(close_lbl, COLOR_TEXT_SECONDARY, 0);
    lv_obj_center(close_lbl);
    lv_obj_add_event_cb(close_btn, close_event_panel_handler, LV_EVENT_CLICKED, NULL);

    lbl_event_title = lv_label_create(event_panel);
    lv_label_set_text(lbl_event_title, "Select a date");
    lv_obj_set_style_text_font(lbl_event_title, FONT_SIZE_BODY, 0);
    lv_obj_set_style_text_color(lbl_event_title, COLOR_NEON_GREEN, 0);
    lv_obj_align(lbl_event_title, LV_ALIGN_TOP_LEFT, 10, 10);

    lbl_event_details = lv_label_create(event_panel);
    lv_label_set_text(lbl_event_details, "");
    lv_obj_set_width(lbl_event_details, 220);
    lv_label_set_long_mode(lbl_event_details, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(lbl_event_details, FONT_SIZE_SMALL, 0);
    lv_obj_set_style_text_color(lbl_event_details, COLOR_WHITE, 0);
    lv_obj_align(lbl_event_details, LV_ALIGN_TOP_LEFT, 10, 40);

    /* Legend panel */
    lv_obj_t *legend = lv_obj_create(scr_calendar);
    lv_obj_set_size(legend, 250, 160);
    lv_obj_align(legend, LV_ALIGN_BOTTOM_RIGHT, -20, -80);
    ui_apply_card_style(legend);
    lv_obj_clear_flag(legend, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *legend_title = lv_label_create(legend);
    lv_label_set_text(legend_title, "Event Types");
    lv_obj_set_style_text_font(legend_title, FONT_SIZE_BODY, 0);
    lv_obj_set_style_text_color(legend_title, COLOR_WHITE, 0);
    lv_obj_align(legend_title, LV_ALIGN_TOP_LEFT, 10, 5);

    const char *legend_items[] = {
        LV_SYMBOL_EYE_OPEN " Tank Care",
        LV_SYMBOL_EDIT " Test",
        LV_SYMBOL_SETTINGS " Project",
        LV_SYMBOL_OK " Birthday",
        LV_SYMBOL_HOME " Holiday"
    };

    for (int i = 0; i < 5; i++) {
        lv_obj_t *item = lv_label_create(legend);
        lv_label_set_text(item, legend_items[i]);
        lv_obj_set_style_text_font(item, FONT_SIZE_SMALL, 0);
        lv_obj_set_style_text_color(item, COLOR_TEXT_SECONDARY, 0);
        lv_obj_align(item, LV_ALIGN_TOP_LEFT, 10, 30 + i * 22);
    }

    /* Initial display update */
    update_calendar_display();

    /* Bottom dock */
    ui_create_dock(scr_calendar);

    ESP_LOGI(TAG, "Calendar screen created");
}
