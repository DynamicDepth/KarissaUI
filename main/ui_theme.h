/**
 * @file ui_theme.h
 * @brief Central theme and styles for Karissa UI
 */

#ifndef UI_THEME_H
#define UI_THEME_H

#include "lvgl.h"
#include "karissa_types.h"

/* ========== Color Definitions ========== */
#define COLOR_BG_MAIN       lv_color_hex(0x1A1A2E)  /* Deep dark blue-gray */
#define COLOR_BG_CARD       lv_color_hex(0x16213E)  /* Slightly lighter card bg */
#define COLOR_NEON_GREEN    lv_color_hex(0x00FF88)  /* Primary accent */
#define COLOR_NEON_PINK     lv_color_hex(0xFF69B4)  /* Secondary accent */
#define COLOR_WHITE         lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_PRIMARY  lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_SECONDARY lv_color_hex(0xB0B0B0)
#define COLOR_SUCCESS       lv_color_hex(0x00FF88)
#define COLOR_WARNING       lv_color_hex(0xFFD93D)
#define COLOR_DANGER        lv_color_hex(0xFF6B6B)
#define COLOR_BOARD_LIGHT   lv_color_hex(0xF0D9B5)  /* Chess/Checkers light tile */
#define COLOR_BOARD_DARK    lv_color_hex(0xB58863)  /* Chess/Checkers dark tile */
#define COLOR_CONNECT4_BG   lv_color_hex(0x0066CC)  /* Connect 4 board blue */

/* ========== Font Sizes ========== */
#define FONT_SIZE_HEADER    &lv_font_montserrat_28
#define FONT_SIZE_TITLE     &lv_font_montserrat_22
#define FONT_SIZE_BODY      &lv_font_montserrat_16
#define FONT_SIZE_SMALL     &lv_font_montserrat_14

/* ========== Spacing Constants ========== */
#define PADDING_SMALL       8
#define PADDING_MEDIUM      16
#define PADDING_LARGE       24
#define RADIUS_SMALL        8
#define RADIUS_MEDIUM       12
#define RADIUS_LARGE        16

/* ========== Global Styles ========== */
extern lv_style_t style_bg_main;
extern lv_style_t style_card;
extern lv_style_t style_card_hover;
extern lv_style_t style_button_primary;
extern lv_style_t style_button_secondary;
extern lv_style_t style_button_pressed;
extern lv_style_t style_header;
extern lv_style_t style_text_title;
extern lv_style_t style_text_body;
extern lv_style_t style_board_tile_light;
extern lv_style_t style_board_tile_dark;
extern lv_style_t style_progress_bar;
extern lv_style_t style_progress_indicator;
extern lv_style_t style_tab_btn;
extern lv_style_t style_tab_btn_active;
extern lv_style_t style_calendar_cell;
extern lv_style_t style_calendar_today;

/**
 * @brief Initialize all UI styles and theme
 * @note Must be called after LVGL is initialized
 */
void ui_theme_init(void);

/**
 * @brief Apply card style with hover effect to an object
 * @param obj The object to style
 */
void ui_apply_card_style(lv_obj_t *obj);

/**
 * @brief Create a styled button with text
 * @param parent Parent container
 * @param text Button label text
 * @param is_primary Use primary (green) or secondary (pink) style
 * @return Pointer to created button
 */
lv_obj_t *ui_create_styled_button(lv_obj_t *parent, const char *text, bool is_primary);

/**
 * @brief Create a styled label
 * @param parent Parent container
 * @param text Label text
 * @param font Font to use
 * @param color Text color
 * @return Pointer to created label
 */
lv_obj_t *ui_create_styled_label(lv_obj_t *parent, const char *text,
                                  const lv_font_t *font, lv_color_t color);

/**
 * @brief Create a navigation dock button
 * @param parent Parent container
 * @param symbol LVGL symbol for icon
 * @param screen Target screen
 * @return Pointer to created button
 */
lv_obj_t *ui_create_dock_button(lv_obj_t *parent, const char *symbol, screen_t screen);

#endif /* UI_THEME_H */
