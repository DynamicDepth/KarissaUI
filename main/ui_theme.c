/**
 * @file ui_theme.c
 * @brief Central theme and styles implementation for Karissa UI
 */

#include "ui_theme.h"
#include "karissa_types.h"
#include "ui_screens.h"

/* ========== Global Style Definitions ========== */
lv_style_t style_bg_main;
lv_style_t style_card;
lv_style_t style_card_hover;
lv_style_t style_button_primary;
lv_style_t style_button_secondary;
lv_style_t style_button_pressed;
lv_style_t style_header;
lv_style_t style_text_title;
lv_style_t style_text_body;
lv_style_t style_board_tile_light;
lv_style_t style_board_tile_dark;
lv_style_t style_progress_bar;
lv_style_t style_progress_indicator;
lv_style_t style_tab_btn;
lv_style_t style_tab_btn_active;
lv_style_t style_calendar_cell;
lv_style_t style_calendar_today;

void ui_theme_init(void)
{
    /* Background main style */
    lv_style_init(&style_bg_main);
    lv_style_set_bg_color(&style_bg_main, COLOR_BG_MAIN);
    lv_style_set_bg_opa(&style_bg_main, LV_OPA_COVER);
    lv_style_set_border_width(&style_bg_main, 0);
    lv_style_set_radius(&style_bg_main, 0);
    lv_style_set_pad_all(&style_bg_main, 0);

    /* Card style */
    lv_style_init(&style_card);
    lv_style_set_bg_color(&style_card, COLOR_BG_CARD);
    lv_style_set_bg_opa(&style_card, LV_OPA_COVER);
    lv_style_set_border_width(&style_card, 2);
    lv_style_set_border_color(&style_card, lv_color_hex(0x2A2A4A));
    lv_style_set_radius(&style_card, RADIUS_LARGE);
    lv_style_set_pad_all(&style_card, PADDING_MEDIUM);
    lv_style_set_shadow_width(&style_card, 15);
    lv_style_set_shadow_color(&style_card, lv_color_hex(0x000000));
    lv_style_set_shadow_opa(&style_card, LV_OPA_30);

    /* Card hover style */
    lv_style_init(&style_card_hover);
    lv_style_set_border_color(&style_card_hover, COLOR_NEON_GREEN);
    lv_style_set_shadow_color(&style_card_hover, COLOR_NEON_GREEN);
    lv_style_set_shadow_opa(&style_card_hover, LV_OPA_50);

    /* Primary button style (neon green) */
    lv_style_init(&style_button_primary);
    lv_style_set_bg_color(&style_button_primary, COLOR_NEON_GREEN);
    lv_style_set_bg_opa(&style_button_primary, LV_OPA_COVER);
    lv_style_set_text_color(&style_button_primary, lv_color_hex(0x1A1A2E));
    lv_style_set_text_font(&style_button_primary, FONT_SIZE_BODY);
    lv_style_set_radius(&style_button_primary, RADIUS_MEDIUM);
    lv_style_set_pad_hor(&style_button_primary, PADDING_LARGE);
    lv_style_set_pad_ver(&style_button_primary, PADDING_SMALL);
    lv_style_set_border_width(&style_button_primary, 0);
    lv_style_set_shadow_width(&style_button_primary, 10);
    lv_style_set_shadow_color(&style_button_primary, COLOR_NEON_GREEN);
    lv_style_set_shadow_opa(&style_button_primary, LV_OPA_40);

    /* Secondary button style (neon pink) */
    lv_style_init(&style_button_secondary);
    lv_style_set_bg_color(&style_button_secondary, COLOR_NEON_PINK);
    lv_style_set_bg_opa(&style_button_secondary, LV_OPA_COVER);
    lv_style_set_text_color(&style_button_secondary, COLOR_WHITE);
    lv_style_set_text_font(&style_button_secondary, FONT_SIZE_BODY);
    lv_style_set_radius(&style_button_secondary, RADIUS_MEDIUM);
    lv_style_set_pad_hor(&style_button_secondary, PADDING_LARGE);
    lv_style_set_pad_ver(&style_button_secondary, PADDING_SMALL);
    lv_style_set_border_width(&style_button_secondary, 0);
    lv_style_set_shadow_width(&style_button_secondary, 10);
    lv_style_set_shadow_color(&style_button_secondary, COLOR_NEON_PINK);
    lv_style_set_shadow_opa(&style_button_secondary, LV_OPA_40);

    /* Button pressed style */
    lv_style_init(&style_button_pressed);
    lv_style_set_transform_width(&style_button_pressed, -2);
    lv_style_set_transform_height(&style_button_pressed, -2);
    lv_style_set_shadow_opa(&style_button_pressed, LV_OPA_70);

    /* Header style */
    lv_style_init(&style_header);
    lv_style_set_text_color(&style_header, COLOR_WHITE);
    lv_style_set_text_font(&style_header, FONT_SIZE_HEADER);

    /* Title text style */
    lv_style_init(&style_text_title);
    lv_style_set_text_color(&style_text_title, COLOR_WHITE);
    lv_style_set_text_font(&style_text_title, FONT_SIZE_TITLE);

    /* Body text style */
    lv_style_init(&style_text_body);
    lv_style_set_text_color(&style_text_body, COLOR_TEXT_SECONDARY);
    lv_style_set_text_font(&style_text_body, FONT_SIZE_BODY);

    /* Board tile light style */
    lv_style_init(&style_board_tile_light);
    lv_style_set_bg_color(&style_board_tile_light, COLOR_BOARD_LIGHT);
    lv_style_set_bg_opa(&style_board_tile_light, LV_OPA_COVER);
    lv_style_set_radius(&style_board_tile_light, 2);
    lv_style_set_border_width(&style_board_tile_light, 0);

    /* Board tile dark style */
    lv_style_init(&style_board_tile_dark);
    lv_style_set_bg_color(&style_board_tile_dark, COLOR_BOARD_DARK);
    lv_style_set_bg_opa(&style_board_tile_dark, LV_OPA_COVER);
    lv_style_set_radius(&style_board_tile_dark, 2);
    lv_style_set_border_width(&style_board_tile_dark, 0);

    /* Progress bar background */
    lv_style_init(&style_progress_bar);
    lv_style_set_bg_color(&style_progress_bar, lv_color_hex(0x2A2A4A));
    lv_style_set_bg_opa(&style_progress_bar, LV_OPA_COVER);
    lv_style_set_radius(&style_progress_bar, RADIUS_SMALL);

    /* Progress bar indicator */
    lv_style_init(&style_progress_indicator);
    lv_style_set_bg_color(&style_progress_indicator, COLOR_NEON_GREEN);
    lv_style_set_bg_opa(&style_progress_indicator, LV_OPA_COVER);
    lv_style_set_radius(&style_progress_indicator, RADIUS_SMALL);

    /* Tab button style */
    lv_style_init(&style_tab_btn);
    lv_style_set_bg_color(&style_tab_btn, lv_color_hex(0x2A2A4A));
    lv_style_set_bg_opa(&style_tab_btn, LV_OPA_COVER);
    lv_style_set_text_color(&style_tab_btn, COLOR_TEXT_SECONDARY);
    lv_style_set_text_font(&style_tab_btn, FONT_SIZE_SMALL);
    lv_style_set_radius(&style_tab_btn, RADIUS_SMALL);
    lv_style_set_pad_all(&style_tab_btn, PADDING_SMALL);
    lv_style_set_border_width(&style_tab_btn, 0);

    /* Tab button active style */
    lv_style_init(&style_tab_btn_active);
    lv_style_set_bg_color(&style_tab_btn_active, COLOR_NEON_GREEN);
    lv_style_set_text_color(&style_tab_btn_active, lv_color_hex(0x1A1A2E));

    /* Calendar cell style */
    lv_style_init(&style_calendar_cell);
    lv_style_set_bg_color(&style_calendar_cell, COLOR_BG_CARD);
    lv_style_set_bg_opa(&style_calendar_cell, LV_OPA_COVER);
    lv_style_set_text_color(&style_calendar_cell, COLOR_WHITE);
    lv_style_set_text_font(&style_calendar_cell, FONT_SIZE_BODY);
    lv_style_set_radius(&style_calendar_cell, RADIUS_SMALL);
    lv_style_set_border_width(&style_calendar_cell, 1);
    lv_style_set_border_color(&style_calendar_cell, lv_color_hex(0x2A2A4A));

    /* Calendar today style */
    lv_style_init(&style_calendar_today);
    lv_style_set_border_width(&style_calendar_today, 3);
    lv_style_set_border_color(&style_calendar_today, COLOR_NEON_GREEN);
    lv_style_set_text_font(&style_calendar_today, FONT_SIZE_TITLE);
}

void ui_apply_card_style(lv_obj_t *obj)
{
    lv_obj_add_style(obj, &style_card, LV_PART_MAIN);
    lv_obj_add_style(obj, &style_card_hover, LV_STATE_FOCUSED);
    lv_obj_add_style(obj, &style_card_hover, LV_STATE_PRESSED);
}

lv_obj_t *ui_create_styled_button(lv_obj_t *parent, const char *text, bool is_primary)
{
    lv_obj_t *btn = lv_btn_create(parent);

    if (is_primary) {
        lv_obj_add_style(btn, &style_button_primary, LV_PART_MAIN);
    } else {
        lv_obj_add_style(btn, &style_button_secondary, LV_PART_MAIN);
    }
    lv_obj_add_style(btn, &style_button_pressed, LV_STATE_PRESSED);

    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_center(label);

    return btn;
}

lv_obj_t *ui_create_styled_label(lv_obj_t *parent, const char *text,
                                  const lv_font_t *font, lv_color_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, color, 0);
    return label;
}

static void dock_button_event_cb(lv_event_t *e)
{
    screen_t target = (screen_t)(uintptr_t)lv_event_get_user_data(e);
    ui_switch_screen(target);
}

lv_obj_t *ui_create_dock_button(lv_obj_t *parent, const char *symbol, screen_t screen)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 60, 50);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x2A2A4A), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(btn, RADIUS_MEDIUM, LV_PART_MAIN);
    lv_obj_set_style_border_width(btn, 0, LV_PART_MAIN);
    lv_obj_set_style_shadow_width(btn, 0, LV_PART_MAIN);

    /* Hover/pressed effects */
    lv_obj_set_style_bg_color(btn, COLOR_NEON_GREEN, LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x3A3A5A), LV_STATE_FOCUSED);

    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, symbol);
    lv_obj_set_style_text_font(label, FONT_SIZE_TITLE, 0);
    lv_obj_set_style_text_color(label, COLOR_WHITE, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(0x1A1A2E), LV_STATE_PRESSED);
    lv_obj_center(label);

    lv_obj_add_event_cb(btn, dock_button_event_cb, LV_EVENT_CLICKED,
                        (void *)(uintptr_t)screen);

    return btn;
}
