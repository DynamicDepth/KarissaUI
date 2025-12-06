/**
 * @file ui_screens.h
 * @brief Screen management and navigation for Karissa UI
 */

#ifndef UI_SCREENS_H
#define UI_SCREENS_H

#include "lvgl.h"
#include "karissa_types.h"

/* ========== Screen Objects ========== */
extern lv_obj_t *scr_home;
extern lv_obj_t *scr_tank;
extern lv_obj_t *scr_study;
extern lv_obj_t *scr_games;
extern lv_obj_t *scr_calendar;

/**
 * @brief Initialize all UI screens
 * @note Must be called after LVGL and theme are initialized
 */
void ui_screens_init(void);

/**
 * @brief Switch to a specific screen
 * @param screen Target screen enum
 */
void ui_switch_screen(screen_t screen);

/**
 * @brief Update sensor display on tank screen
 * @param data Sensor data structure
 */
void ui_tank_update_sensors(const sensor_data_t *data);

/**
 * @brief Update the daily verse on home screen
 */
void ui_home_update_verse(void);

/**
 * @brief Refresh game board display
 * @param game Current game type
 */
void ui_games_refresh_board(game_type_t game);

/**
 * @brief Update calendar display for current month
 */
void ui_calendar_refresh(void);

/**
 * @brief Update study quiz display
 */
void ui_study_refresh_question(void);

/**
 * @brief Create the bottom navigation dock
 * @param parent Parent screen object
 * @return Pointer to dock container
 */
lv_obj_t *ui_create_dock(lv_obj_t *parent);

/**
 * @brief Create standard header bar
 * @param parent Parent screen object
 * @param title Header title text
 * @return Pointer to header container
 */
lv_obj_t *ui_create_header(lv_obj_t *parent, const char *title);

/* ========== Individual Screen Creation ========== */
void ui_home_create(void);
void ui_tank_create(void);
void ui_study_create(void);
void ui_games_create(void);
void ui_calendar_create(void);

#endif /* UI_SCREENS_H */
