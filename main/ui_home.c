/**
 * @file ui_home.c
 * @brief Home screen implementation for Karissa UI
 */

#include "ui_screens.h"
#include "ui_theme.h"
#include "bible.h"
#include "esp_log.h"
#include <time.h>
#include <stdio.h>

static const char *TAG = "ui_home";

static lv_obj_t *lbl_verse = NULL;
static lv_obj_t *lbl_date = NULL;

static void card_click_handler(lv_event_t *e)
{
    screen_t target = (screen_t)(uintptr_t)lv_event_get_user_data(e);
    ui_switch_screen(target);
}

static lv_obj_t *create_home_card(lv_obj_t *parent, const char *icon,
                                   const char *title, const char *subtitle,
                                   lv_color_t accent, screen_t target)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_set_size(card, 220, 180);
    ui_apply_card_style(card);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);

    /* Icon */
    lv_obj_t *lbl_icon = lv_label_create(card);
    lv_label_set_text(lbl_icon, icon);
    lv_obj_set_style_text_font(lbl_icon, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(lbl_icon, accent, 0);
    lv_obj_align(lbl_icon, LV_ALIGN_TOP_MID, 0, 10);

    /* Title */
    lv_obj_t *lbl_title = lv_label_create(card);
    lv_label_set_text(lbl_title, title);
    lv_obj_set_style_text_font(lbl_title, FONT_SIZE_TITLE, 0);
    lv_obj_set_style_text_color(lbl_title, COLOR_WHITE, 0);
    lv_obj_align(lbl_title, LV_ALIGN_CENTER, 0, 10);

    /* Subtitle */
    lv_obj_t *lbl_sub = lv_label_create(card);
    lv_label_set_text(lbl_sub, subtitle);
    lv_obj_set_style_text_font(lbl_sub, FONT_SIZE_SMALL, 0);
    lv_obj_set_style_text_color(lbl_sub, COLOR_TEXT_SECONDARY, 0);
    lv_obj_align(lbl_sub, LV_ALIGN_BOTTOM_MID, 0, -15);

    /* Click event */
    lv_obj_add_event_cb(card, card_click_handler, LV_EVENT_CLICKED,
                        (void *)(uintptr_t)target);

    return card;
}

void ui_home_update_verse(void)
{
    if (lbl_verse != NULL) {
        const bible_verse_t *verse = bible_get_current_verse();
        if (verse != NULL) {
            static char verse_buf[256];
            snprintf(verse_buf, sizeof(verse_buf), "\"%s\" - %s %d:%d",
                     verse->text, verse->book, verse->chapter, verse->verse_start);
            lv_label_set_text(lbl_verse, verse_buf);
        }
    }
}

void ui_home_create(void)
{
    ESP_LOGI(TAG, "Creating home screen");

    scr_home = lv_obj_create(NULL);
    lv_obj_add_style(scr_home, &style_bg_main, LV_PART_MAIN);
    lv_obj_clear_flag(scr_home, LV_OBJ_FLAG_SCROLLABLE);

    /* Header */
    lv_obj_t *header = ui_create_header(scr_home, "Karissa's Control Panel");

    /* Date label in header */
    lbl_date = lv_label_create(lv_obj_get_parent(header) ? scr_home : header);
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    static char date_buf[32];
    strftime(date_buf, sizeof(date_buf), "%B %d, %Y", t);
    lv_label_set_text(lbl_date, date_buf);
    lv_obj_set_style_text_font(lbl_date, FONT_SIZE_BODY, 0);
    lv_obj_set_style_text_color(lbl_date, COLOR_TEXT_SECONDARY, 0);
    lv_obj_align(lbl_date, LV_ALIGN_TOP_RIGHT, -30, 25);

    /* Main content area */
    lv_obj_t *content = lv_obj_create(scr_home);
    lv_obj_set_size(content, KARISSA_LCD_H_RES - 40, 400);
    lv_obj_align(content, LV_ALIGN_TOP_MID, 0, 80);
    lv_obj_set_style_bg_opa(content, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(content, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(content, 0, LV_PART_MAIN);
    lv_obj_set_flex_flow(content, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(content, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);

    /* Create the 4 main cards */
    create_home_card(content, LV_SYMBOL_EYE_OPEN, "Snake Tank",
                     "Monitor Slinky's home", COLOR_NEON_GREEN, SCREEN_TANK);

    create_home_card(content, LV_SYMBOL_EDIT, "Study Zone",
                     "Learn something new!", COLOR_NEON_PINK, SCREEN_STUDY);

    create_home_card(content, LV_SYMBOL_PLAY, "Games",
                     "Chess, Checkers & more", lv_color_hex(0x9B59B6), SCREEN_GAMES);

    create_home_card(content, LV_SYMBOL_LIST, "Calendar",
                     "Stay organized", lv_color_hex(0x3498DB), SCREEN_CALENDAR);

    /* Today's verse footer */
    lv_obj_t *verse_container = lv_obj_create(scr_home);
    lv_obj_set_size(verse_container, KARISSA_LCD_H_RES - 80, 60);
    lv_obj_align(verse_container, LV_ALIGN_BOTTOM_MID, 0, -80);
    lv_obj_set_style_bg_color(verse_container, lv_color_hex(0x16213E), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(verse_container, LV_OPA_80, LV_PART_MAIN);
    lv_obj_set_style_radius(verse_container, RADIUS_MEDIUM, LV_PART_MAIN);
    lv_obj_set_style_border_width(verse_container, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(verse_container, COLOR_NEON_PINK, LV_PART_MAIN);
    lv_obj_clear_flag(verse_container, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *verse_title = lv_label_create(verse_container);
    lv_label_set_text(verse_title, LV_SYMBOL_DUMMY " Today's Verse:");
    lv_obj_set_style_text_font(verse_title, FONT_SIZE_SMALL, 0);
    lv_obj_set_style_text_color(verse_title, COLOR_NEON_PINK, 0);
    lv_obj_align(verse_title, LV_ALIGN_TOP_LEFT, 5, 2);

    lbl_verse = lv_label_create(verse_container);
    lv_label_set_long_mode(lbl_verse, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_width(lbl_verse, KARISSA_LCD_H_RES - 120);
    lv_obj_set_style_text_font(lbl_verse, FONT_SIZE_SMALL, 0);
    lv_obj_set_style_text_color(lbl_verse, COLOR_TEXT_SECONDARY, 0);
    lv_obj_align(lbl_verse, LV_ALIGN_BOTTOM_LEFT, 5, -5);

    /* Set initial verse */
    ui_home_update_verse();

    /* Bottom dock */
    ui_create_dock(scr_home);

    ESP_LOGI(TAG, "Home screen created");
}
