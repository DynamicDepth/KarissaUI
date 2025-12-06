/**
 * @file karissa_types.h
 * @brief Core type definitions for Karissa UI
 */

#ifndef KARISSA_TYPES_H
#define KARISSA_TYPES_H

#include <stdint.h>
#include <stdbool.h>

/* ========== Display Configuration ========== */
#define KARISSA_LCD_H_RES       1024
#define KARISSA_LCD_V_RES       600
#define KARISSA_LCD_BIT_DEPTH   16

/* ========== Subject Types ========== */
typedef enum {
    SUBJECT_MATH = 0,
    SUBJECT_SCIENCE,
    SUBJECT_ELA,
    SUBJECT_HISTORY,
    SUBJECT_STEM,
    SUBJECT_BIBLE,
    SUBJECT_COUNT
} subject_t;

/* ========== Game Types ========== */
typedef enum {
    GAME_CHECKERS = 0,
    GAME_CHESS,
    GAME_CONNECT4,
    GAME_COUNT
} game_type_t;

/* ========== Bible Topic Types ========== */
typedef enum {
    BIBLE_TOPIC_ALL = 0,
    BIBLE_TOPIC_LOVE,
    BIBLE_TOPIC_WISDOM,
    BIBLE_TOPIC_COURAGE,
    BIBLE_TOPIC_KINDNESS,
    BIBLE_TOPIC_FAITH,
    BIBLE_TOPIC_HOPE,
    BIBLE_TOPIC_COUNT
} bible_topic_t;

/* ========== Calendar Event Types ========== */
typedef enum {
    EVENT_NONE = 0,
    EVENT_TANK,
    EVENT_TEST,
    EVENT_PROJECT,
    EVENT_BIRTHDAY,
    EVENT_HOLIDAY,
    EVENT_COUNT
} calendar_event_type_t;

/* ========== Screen Types ========== */
typedef enum {
    SCREEN_HOME = 0,
    SCREEN_TANK,
    SCREEN_STUDY,
    SCREEN_GAMES,
    SCREEN_CALENDAR,
    SCREEN_COUNT
} screen_t;

/* ========== Bible Verse Structure ========== */
typedef struct {
    const char *book;
    uint8_t chapter;
    uint8_t verse_start;
    uint8_t verse_end;
    const char *text;
    bible_topic_t topic;
} bible_verse_t;

/* ========== Quiz Question Structure ========== */
typedef struct {
    const char *question;
    const char *options[4];
    uint8_t correct_index;
    subject_t subject;
} quiz_question_t;

/* ========== Calendar Event Structure ========== */
typedef struct {
    uint8_t day;
    uint8_t month;
    uint16_t year;
    calendar_event_type_t type;
    const char *description;
} calendar_event_t;

/* ========== Sensor Data Structure ========== */
typedef struct {
    float temp_f;
    float humidity;
    bool valid;
    uint32_t last_update_ms;
} sensor_data_t;

/* ========== Checkers Piece ========== */
typedef enum {
    CHECKER_EMPTY = 0,
    CHECKER_RED,
    CHECKER_RED_KING,
    CHECKER_BLACK,
    CHECKER_BLACK_KING
} checker_piece_t;

/* ========== Chess Piece ========== */
typedef enum {
    CHESS_EMPTY = 0,
    CHESS_WHITE_PAWN,
    CHESS_WHITE_ROOK,
    CHESS_WHITE_KNIGHT,
    CHESS_WHITE_BISHOP,
    CHESS_WHITE_QUEEN,
    CHESS_WHITE_KING,
    CHESS_BLACK_PAWN,
    CHESS_BLACK_ROOK,
    CHESS_BLACK_KNIGHT,
    CHESS_BLACK_BISHOP,
    CHESS_BLACK_QUEEN,
    CHESS_BLACK_KING
} chess_piece_t;

/* ========== Connect 4 Cell ========== */
typedef enum {
    C4_EMPTY = 0,
    C4_RED,
    C4_YELLOW
} connect4_cell_t;

/* ========== Game States ========== */
typedef struct {
    checker_piece_t board[8][8];
    bool red_turn;
    int8_t selected_row;
    int8_t selected_col;
    bool game_over;
    bool red_wins;
} checkers_state_t;

typedef struct {
    chess_piece_t board[8][8];
    bool white_turn;
    int8_t selected_row;
    int8_t selected_col;
    bool game_over;
    bool white_wins;
} chess_state_t;

typedef struct {
    connect4_cell_t board[6][7];
    bool red_turn;
    bool game_over;
    bool red_wins;
    bool is_draw;
} connect4_state_t;

/* ========== Quiz State ========== */
typedef struct {
    subject_t current_subject;
    uint16_t current_question_index;
    uint16_t correct_count;
    uint16_t total_answered;
} quiz_state_t;

/* ========== UI State ========== */
typedef struct {
    screen_t current_screen;
    screen_t previous_screen;

    /* Study Zone */
    quiz_state_t quiz;
    uint16_t subject_scores[SUBJECT_COUNT];
    uint16_t subject_totals[SUBJECT_COUNT];

    /* Bible */
    bible_topic_t bible_topic_filter;
    uint16_t bible_verse_index;

    /* Games */
    game_type_t current_game;
    checkers_state_t checkers;
    chess_state_t chess;
    connect4_state_t connect4;

    /* Calendar */
    uint8_t calendar_month;
    uint16_t calendar_year;

    /* Sensors */
    sensor_data_t tank_sensors;

    /* Misc */
    bool camera_connected;
    uint32_t last_verse_change_ms;
} ui_state_t;

/* ========== Global UI State ========== */
extern ui_state_t g_ui_state;

#endif /* KARISSA_TYPES_H */
