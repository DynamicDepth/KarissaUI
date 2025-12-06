/**
 * @file ui_games.c
 * @brief Games screen implementation - Chess, Checkers, Connect 4
 */

#include "ui_screens.h"
#include "ui_theme.h"
#include "games.h"
#include "esp_log.h"

static const char *TAG = "ui_games";

/* UI Elements */
static lv_obj_t *tabview = NULL;
static lv_obj_t *game_boards[GAME_COUNT] = {NULL};
static lv_obj_t *lbl_turn[GAME_COUNT] = {NULL};
__attribute__((unused)) static lv_obj_t *lbl_status[GAME_COUNT] = {NULL};
static lv_obj_t *board_tiles[8][8] = {{NULL}};  /* For Chess/Checkers */
__attribute__((unused)) static lv_obj_t *c4_columns[7] = {NULL};  /* Connect 4 columns */
static lv_obj_t *c4_cells[6][7] = {{NULL}};      /* Connect 4 cells */

/* Current selection for Chess/Checkers */
static int8_t selected_row = -1;
static int8_t selected_col = -1;

/* Tile size calculation */
#define CHESS_BOARD_SIZE    360
#define CHESS_TILE_SIZE     (CHESS_BOARD_SIZE / 8)
#define C4_CELL_SIZE        50

static void update_turn_label(game_type_t game)
{
    if (lbl_turn[game] == NULL) return;

    const char *turn_text = "";

    switch (game) {
        case GAME_CHECKERS:
            if (g_ui_state.checkers.game_over) {
                turn_text = g_ui_state.checkers.red_wins ? "Red Wins!" : "Black Wins!";
            } else {
                turn_text = g_ui_state.checkers.red_turn ? "Red's Turn" : "Black's Turn";
            }
            break;

        case GAME_CHESS:
            if (g_ui_state.chess.game_over) {
                turn_text = g_ui_state.chess.white_wins ? "White Wins!" : "Black Wins!";
            } else {
                turn_text = g_ui_state.chess.white_turn ? "White's Turn" : "Black's Turn";
            }
            break;

        case GAME_CONNECT4:
            if (g_ui_state.connect4.game_over) {
                if (g_ui_state.connect4.is_draw) {
                    turn_text = "It's a Draw!";
                } else {
                    turn_text = g_ui_state.connect4.red_wins ? "Red Wins!" : "Yellow Wins!";
                }
            } else {
                turn_text = g_ui_state.connect4.red_turn ? "Red's Turn" : "Yellow's Turn";
            }
            break;

        default:
            break;
    }

    lv_label_set_text(lbl_turn[game], turn_text);
}

static void refresh_checkers_board(void)
{
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if (board_tiles[row][col] == NULL) continue;

            lv_obj_t *tile = board_tiles[row][col];
            checker_piece_t piece = g_ui_state.checkers.board[row][col];

            /* Clear existing children except background */
            lv_obj_clean(tile);

            /* Set tile color */
            bool is_dark = (row + col) % 2 == 1;
            lv_obj_set_style_bg_color(tile, is_dark ? COLOR_BOARD_DARK : COLOR_BOARD_LIGHT, LV_PART_MAIN);

            /* Highlight selected tile */
            if (row == selected_row && col == selected_col) {
                lv_obj_set_style_border_width(tile, 3, LV_PART_MAIN);
                lv_obj_set_style_border_color(tile, COLOR_NEON_GREEN, LV_PART_MAIN);
            } else {
                lv_obj_set_style_border_width(tile, 0, LV_PART_MAIN);
            }

            /* Add piece if present */
            if (piece != CHECKER_EMPTY) {
                lv_obj_t *piece_obj = lv_obj_create(tile);
                lv_obj_set_size(piece_obj, CHESS_TILE_SIZE - 10, CHESS_TILE_SIZE - 10);
                lv_obj_center(piece_obj);
                lv_obj_set_style_radius(piece_obj, LV_RADIUS_CIRCLE, LV_PART_MAIN);
                lv_obj_set_style_border_width(piece_obj, 2, LV_PART_MAIN);
                lv_obj_set_style_border_color(piece_obj, lv_color_hex(0x333333), LV_PART_MAIN);
                lv_obj_clear_flag(piece_obj, LV_OBJ_FLAG_SCROLLABLE);

                if (piece == CHECKER_RED || piece == CHECKER_RED_KING) {
                    lv_obj_set_style_bg_color(piece_obj, lv_color_hex(0xCC3333), LV_PART_MAIN);
                } else {
                    lv_obj_set_style_bg_color(piece_obj, lv_color_hex(0x222222), LV_PART_MAIN);
                }

                /* King marker */
                if (piece == CHECKER_RED_KING || piece == CHECKER_BLACK_KING) {
                    lv_obj_t *crown = lv_label_create(piece_obj);
                    lv_label_set_text(crown, "K");
                    lv_obj_set_style_text_color(crown, COLOR_WHITE, 0);
                    lv_obj_set_style_text_font(crown, FONT_SIZE_BODY, 0);
                    lv_obj_center(crown);
                }
            }
        }
    }

    update_turn_label(GAME_CHECKERS);
}

static void refresh_chess_board(void)
{
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if (board_tiles[row][col] == NULL) continue;

            lv_obj_t *tile = board_tiles[row][col];
            chess_piece_t piece = g_ui_state.chess.board[row][col];

            /* Clear existing children */
            lv_obj_clean(tile);

            /* Set tile color */
            bool is_dark = (row + col) % 2 == 1;
            lv_obj_set_style_bg_color(tile, is_dark ? COLOR_BOARD_DARK : COLOR_BOARD_LIGHT, LV_PART_MAIN);

            /* Highlight selected tile */
            if (row == selected_row && col == selected_col) {
                lv_obj_set_style_border_width(tile, 3, LV_PART_MAIN);
                lv_obj_set_style_border_color(tile, COLOR_NEON_GREEN, LV_PART_MAIN);
            } else {
                lv_obj_set_style_border_width(tile, 0, LV_PART_MAIN);
            }

            /* Add piece if present */
            if (piece != CHESS_EMPTY) {
                lv_obj_t *piece_lbl = lv_label_create(tile);
                lv_label_set_text(piece_lbl, chess_get_piece_symbol(piece));
                lv_obj_set_style_text_font(piece_lbl, &lv_font_montserrat_28, 0);

                /* White pieces in white, black pieces in dark gray */
                bool is_white = (piece >= CHESS_WHITE_PAWN && piece <= CHESS_WHITE_KING);
                lv_obj_set_style_text_color(piece_lbl, is_white ? COLOR_WHITE : lv_color_hex(0x111111), 0);
                lv_obj_center(piece_lbl);
            }
        }
    }

    update_turn_label(GAME_CHESS);
}

static void refresh_connect4_board(void)
{
    for (int row = 0; row < 6; row++) {
        for (int col = 0; col < 7; col++) {
            if (c4_cells[row][col] == NULL) continue;

            connect4_cell_t cell = g_ui_state.connect4.board[row][col];
            lv_obj_t *cell_obj = c4_cells[row][col];

            lv_color_t color;
            switch (cell) {
                case C4_RED:
                    color = lv_color_hex(0xCC3333);
                    break;
                case C4_YELLOW:
                    color = lv_color_hex(0xFFCC00);
                    break;
                default:
                    color = lv_color_hex(0x16213E);
                    break;
            }

            lv_obj_set_style_bg_color(cell_obj, color, LV_PART_MAIN);
        }
    }

    update_turn_label(GAME_CONNECT4);
}

void ui_games_refresh_board(game_type_t game)
{
    switch (game) {
        case GAME_CHECKERS:
            refresh_checkers_board();
            break;
        case GAME_CHESS:
            refresh_chess_board();
            break;
        case GAME_CONNECT4:
            refresh_connect4_board();
            break;
        default:
            break;
    }
}

static void checkers_tile_click(lv_event_t *e)
{
    if (g_ui_state.checkers.game_over) return;

    int pos = (int)(uintptr_t)lv_event_get_user_data(e);
    int8_t row = pos / 8;
    int8_t col = pos % 8;

    checker_piece_t piece = g_ui_state.checkers.board[row][col];

    /* Check if clicking own piece to select */
    bool is_own = (g_ui_state.checkers.red_turn &&
                   (piece == CHECKER_RED || piece == CHECKER_RED_KING)) ||
                  (!g_ui_state.checkers.red_turn &&
                   (piece == CHECKER_BLACK || piece == CHECKER_BLACK_KING));

    if (is_own) {
        /* Select this piece */
        selected_row = row;
        selected_col = col;
        refresh_checkers_board();
        return;
    }

    /* Try to move selected piece here */
    if (selected_row >= 0 && selected_col >= 0) {
        if (checkers_make_move(&g_ui_state.checkers, selected_row, selected_col, row, col)) {
            selected_row = -1;
            selected_col = -1;
            refresh_checkers_board();
        }
    }
}

static void chess_tile_click(lv_event_t *e)
{
    if (g_ui_state.chess.game_over) return;

    int pos = (int)(uintptr_t)lv_event_get_user_data(e);
    int8_t row = pos / 8;
    int8_t col = pos % 8;

    chess_piece_t piece = g_ui_state.chess.board[row][col];

    /* Check if clicking own piece to select */
    if (chess_is_current_player_piece(&g_ui_state.chess, piece)) {
        selected_row = row;
        selected_col = col;
        refresh_chess_board();
        return;
    }

    /* Try to move selected piece here */
    if (selected_row >= 0 && selected_col >= 0) {
        if (chess_make_move(&g_ui_state.chess, selected_row, selected_col, row, col)) {
            selected_row = -1;
            selected_col = -1;
            refresh_chess_board();
        }
    }
}

static void connect4_column_click(lv_event_t *e)
{
    if (g_ui_state.connect4.game_over) return;

    int8_t col = (int8_t)(uintptr_t)lv_event_get_user_data(e);

    if (connect4_drop_piece(&g_ui_state.connect4, col) >= 0) {
        refresh_connect4_board();
    }
}

static void new_game_handler(lv_event_t *e)
{
    game_type_t game = (game_type_t)(uintptr_t)lv_event_get_user_data(e);

    selected_row = -1;
    selected_col = -1;

    switch (game) {
        case GAME_CHECKERS:
            checkers_init(&g_ui_state.checkers);
            refresh_checkers_board();
            break;
        case GAME_CHESS:
            chess_init(&g_ui_state.chess);
            refresh_chess_board();
            break;
        case GAME_CONNECT4:
            connect4_init(&g_ui_state.connect4);
            refresh_connect4_board();
            break;
        default:
            break;
    }

    ESP_LOGI(TAG, "New %s game started", games_get_name(game));
}

static lv_obj_t *create_checkers_tab(lv_obj_t *parent)
{
    lv_obj_t *container = lv_obj_create(parent);
    lv_obj_set_size(container, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(container, 0, LV_PART_MAIN);
    lv_obj_clear_flag(container, LV_OBJ_FLAG_SCROLLABLE);

    /* Board container */
    lv_obj_t *board = lv_obj_create(container);
    lv_obj_set_size(board, CHESS_BOARD_SIZE + 4, CHESS_BOARD_SIZE + 4);
    lv_obj_align(board, LV_ALIGN_LEFT_MID, 50, 0);
    lv_obj_set_style_bg_color(board, lv_color_hex(0x333333), LV_PART_MAIN);
    lv_obj_set_style_radius(board, 4, LV_PART_MAIN);
    lv_obj_set_style_pad_all(board, 2, LV_PART_MAIN);
    lv_obj_clear_flag(board, LV_OBJ_FLAG_SCROLLABLE);
    game_boards[GAME_CHECKERS] = board;

    /* Create tiles */
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            lv_obj_t *tile = lv_obj_create(board);
            lv_obj_set_size(tile, CHESS_TILE_SIZE, CHESS_TILE_SIZE);
            lv_obj_set_pos(tile, col * CHESS_TILE_SIZE, row * CHESS_TILE_SIZE);
            lv_obj_set_style_radius(tile, 0, LV_PART_MAIN);
            lv_obj_set_style_border_width(tile, 0, LV_PART_MAIN);
            lv_obj_set_style_pad_all(tile, 0, LV_PART_MAIN);
            lv_obj_clear_flag(tile, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_add_flag(tile, LV_OBJ_FLAG_CLICKABLE);

            int pos = row * 8 + col;
            lv_obj_add_event_cb(tile, checkers_tile_click, LV_EVENT_CLICKED,
                               (void *)(uintptr_t)pos);

            board_tiles[row][col] = tile;
        }
    }

    /* Info panel */
    lv_obj_t *info_panel = lv_obj_create(container);
    lv_obj_set_size(info_panel, 280, 200);
    lv_obj_align(info_panel, LV_ALIGN_RIGHT_MID, -50, 0);
    ui_apply_card_style(info_panel);
    lv_obj_clear_flag(info_panel, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(info_panel);
    lv_label_set_text(title, "Checkers");
    lv_obj_set_style_text_font(title, FONT_SIZE_TITLE, 0);
    lv_obj_set_style_text_color(title, COLOR_WHITE, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    lbl_turn[GAME_CHECKERS] = lv_label_create(info_panel);
    lv_label_set_text(lbl_turn[GAME_CHECKERS], "Red's Turn");
    lv_obj_set_style_text_font(lbl_turn[GAME_CHECKERS], FONT_SIZE_BODY, 0);
    lv_obj_set_style_text_color(lbl_turn[GAME_CHECKERS], COLOR_NEON_GREEN, 0);
    lv_obj_align(lbl_turn[GAME_CHECKERS], LV_ALIGN_CENTER, 0, -20);

    lv_obj_t *instructions = lv_label_create(info_panel);
    lv_label_set_text(instructions, "Tap piece to select,\nthen tap destination");
    lv_obj_set_style_text_font(instructions, FONT_SIZE_SMALL, 0);
    lv_obj_set_style_text_color(instructions, COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_align(instructions, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(instructions, LV_ALIGN_CENTER, 0, 20);

    lv_obj_t *btn_new = ui_create_styled_button(info_panel, "New Game", true);
    lv_obj_set_size(btn_new, 140, 40);
    lv_obj_align(btn_new, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_add_event_cb(btn_new, new_game_handler, LV_EVENT_CLICKED,
                        (void *)(uintptr_t)GAME_CHECKERS);

    /* Initialize game */
    checkers_init(&g_ui_state.checkers);

    return container;
}

static lv_obj_t *create_chess_tab(lv_obj_t *parent)
{
    lv_obj_t *container = lv_obj_create(parent);
    lv_obj_set_size(container, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(container, 0, LV_PART_MAIN);
    lv_obj_clear_flag(container, LV_OBJ_FLAG_SCROLLABLE);

    /* Board container */
    lv_obj_t *board = lv_obj_create(container);
    lv_obj_set_size(board, CHESS_BOARD_SIZE + 4, CHESS_BOARD_SIZE + 4);
    lv_obj_align(board, LV_ALIGN_LEFT_MID, 50, 0);
    lv_obj_set_style_bg_color(board, lv_color_hex(0x333333), LV_PART_MAIN);
    lv_obj_set_style_radius(board, 4, LV_PART_MAIN);
    lv_obj_set_style_pad_all(board, 2, LV_PART_MAIN);
    lv_obj_clear_flag(board, LV_OBJ_FLAG_SCROLLABLE);
    game_boards[GAME_CHESS] = board;

    /* Create tiles - reusing board_tiles array */
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            lv_obj_t *tile = lv_obj_create(board);
            lv_obj_set_size(tile, CHESS_TILE_SIZE, CHESS_TILE_SIZE);
            lv_obj_set_pos(tile, col * CHESS_TILE_SIZE, row * CHESS_TILE_SIZE);
            lv_obj_set_style_radius(tile, 0, LV_PART_MAIN);
            lv_obj_set_style_border_width(tile, 0, LV_PART_MAIN);
            lv_obj_set_style_pad_all(tile, 0, LV_PART_MAIN);
            lv_obj_clear_flag(tile, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_add_flag(tile, LV_OBJ_FLAG_CLICKABLE);

            int pos = row * 8 + col;
            lv_obj_add_event_cb(tile, chess_tile_click, LV_EVENT_CLICKED,
                               (void *)(uintptr_t)pos);

            board_tiles[row][col] = tile;
        }
    }

    /* Info panel */
    lv_obj_t *info_panel = lv_obj_create(container);
    lv_obj_set_size(info_panel, 280, 200);
    lv_obj_align(info_panel, LV_ALIGN_RIGHT_MID, -50, 0);
    ui_apply_card_style(info_panel);
    lv_obj_clear_flag(info_panel, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(info_panel);
    lv_label_set_text(title, "Chess");
    lv_obj_set_style_text_font(title, FONT_SIZE_TITLE, 0);
    lv_obj_set_style_text_color(title, COLOR_WHITE, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    lbl_turn[GAME_CHESS] = lv_label_create(info_panel);
    lv_label_set_text(lbl_turn[GAME_CHESS], "White's Turn");
    lv_obj_set_style_text_font(lbl_turn[GAME_CHESS], FONT_SIZE_BODY, 0);
    lv_obj_set_style_text_color(lbl_turn[GAME_CHESS], COLOR_NEON_GREEN, 0);
    lv_obj_align(lbl_turn[GAME_CHESS], LV_ALIGN_CENTER, 0, -20);

    lv_obj_t *instructions = lv_label_create(info_panel);
    lv_label_set_text(instructions, "Simplified rules\nCapture the King to win!");
    lv_obj_set_style_text_font(instructions, FONT_SIZE_SMALL, 0);
    lv_obj_set_style_text_color(instructions, COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_align(instructions, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(instructions, LV_ALIGN_CENTER, 0, 20);

    lv_obj_t *btn_new = ui_create_styled_button(info_panel, "New Game", true);
    lv_obj_set_size(btn_new, 140, 40);
    lv_obj_align(btn_new, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_add_event_cb(btn_new, new_game_handler, LV_EVENT_CLICKED,
                        (void *)(uintptr_t)GAME_CHESS);

    /* Initialize game */
    chess_init(&g_ui_state.chess);

    return container;
}

static lv_obj_t *create_connect4_tab(lv_obj_t *parent)
{
    lv_obj_t *container = lv_obj_create(parent);
    lv_obj_set_size(container, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(container, 0, LV_PART_MAIN);
    lv_obj_clear_flag(container, LV_OBJ_FLAG_SCROLLABLE);

    /* Board container */
    int board_width = 7 * C4_CELL_SIZE + 8 * 6;   /* 7 cells + spacing */
    int board_height = 6 * C4_CELL_SIZE + 7 * 6;  /* 6 rows + spacing */

    lv_obj_t *board = lv_obj_create(container);
    lv_obj_set_size(board, board_width + 20, board_height + 20);
    lv_obj_align(board, LV_ALIGN_LEFT_MID, 50, 0);
    lv_obj_set_style_bg_color(board, COLOR_CONNECT4_BG, LV_PART_MAIN);
    lv_obj_set_style_radius(board, RADIUS_MEDIUM, LV_PART_MAIN);
    lv_obj_set_style_pad_all(board, 10, LV_PART_MAIN);
    lv_obj_clear_flag(board, LV_OBJ_FLAG_SCROLLABLE);
    game_boards[GAME_CONNECT4] = board;

    /* Create cells */
    for (int row = 0; row < 6; row++) {
        for (int col = 0; col < 7; col++) {
            lv_obj_t *cell = lv_obj_create(board);
            lv_obj_set_size(cell, C4_CELL_SIZE, C4_CELL_SIZE);
            lv_obj_set_pos(cell, col * (C4_CELL_SIZE + 6), row * (C4_CELL_SIZE + 6));
            lv_obj_set_style_radius(cell, LV_RADIUS_CIRCLE, LV_PART_MAIN);
            lv_obj_set_style_bg_color(cell, lv_color_hex(0x16213E), LV_PART_MAIN);
            lv_obj_set_style_border_width(cell, 0, LV_PART_MAIN);
            lv_obj_clear_flag(cell, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_add_flag(cell, LV_OBJ_FLAG_CLICKABLE);

            lv_obj_add_event_cb(cell, connect4_column_click, LV_EVENT_CLICKED,
                               (void *)(uintptr_t)col);

            c4_cells[row][col] = cell;
        }
    }

    /* Info panel */
    lv_obj_t *info_panel = lv_obj_create(container);
    lv_obj_set_size(info_panel, 280, 200);
    lv_obj_align(info_panel, LV_ALIGN_RIGHT_MID, -50, 0);
    ui_apply_card_style(info_panel);
    lv_obj_clear_flag(info_panel, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(info_panel);
    lv_label_set_text(title, "Connect 4");
    lv_obj_set_style_text_font(title, FONT_SIZE_TITLE, 0);
    lv_obj_set_style_text_color(title, COLOR_WHITE, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    lbl_turn[GAME_CONNECT4] = lv_label_create(info_panel);
    lv_label_set_text(lbl_turn[GAME_CONNECT4], "Red's Turn");
    lv_obj_set_style_text_font(lbl_turn[GAME_CONNECT4], FONT_SIZE_BODY, 0);
    lv_obj_set_style_text_color(lbl_turn[GAME_CONNECT4], COLOR_NEON_GREEN, 0);
    lv_obj_align(lbl_turn[GAME_CONNECT4], LV_ALIGN_CENTER, 0, -20);

    lv_obj_t *instructions = lv_label_create(info_panel);
    lv_label_set_text(instructions, "Get 4 in a row!\nTap a column to drop");
    lv_obj_set_style_text_font(instructions, FONT_SIZE_SMALL, 0);
    lv_obj_set_style_text_color(instructions, COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_align(instructions, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(instructions, LV_ALIGN_CENTER, 0, 20);

    lv_obj_t *btn_new = ui_create_styled_button(info_panel, "New Game", true);
    lv_obj_set_size(btn_new, 140, 40);
    lv_obj_align(btn_new, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_add_event_cb(btn_new, new_game_handler, LV_EVENT_CLICKED,
                        (void *)(uintptr_t)GAME_CONNECT4);

    /* Initialize game */
    connect4_init(&g_ui_state.connect4);

    return container;
}

static void tab_changed_handler(lv_event_t *e)
{
    (void)e;

    /* Reset selection when switching games */
    selected_row = -1;
    selected_col = -1;

    uint16_t tab_idx = lv_tabview_get_tab_act(tabview);
    g_ui_state.current_game = (game_type_t)tab_idx;

    /* Refresh the appropriate board */
    ui_games_refresh_board(g_ui_state.current_game);

    ESP_LOGI(TAG, "Switched to game: %s", games_get_name(g_ui_state.current_game));
}

void ui_games_create(void)
{
    ESP_LOGI(TAG, "Creating games screen");

    scr_games = lv_obj_create(NULL);
    lv_obj_add_style(scr_games, &style_bg_main, LV_PART_MAIN);
    lv_obj_clear_flag(scr_games, LV_OBJ_FLAG_SCROLLABLE);

    /* Header */
    ui_create_header(scr_games, "Games");

    /* Tab view for games */
    tabview = lv_tabview_create(scr_games, LV_DIR_TOP, 45);
    lv_obj_set_size(tabview, KARISSA_LCD_H_RES - 40, 440);
    lv_obj_align(tabview, LV_ALIGN_TOP_MID, 0, 75);
    lv_obj_set_style_bg_color(tabview, COLOR_BG_MAIN, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(tabview, LV_OPA_COVER, LV_PART_MAIN);

    /* Style tab buttons */
    lv_obj_t *tab_btns = lv_tabview_get_tab_btns(tabview);
    lv_obj_set_style_bg_color(tab_btns, lv_color_hex(0x16213E), LV_PART_MAIN);
    lv_obj_set_style_text_color(tab_btns, COLOR_TEXT_SECONDARY, LV_PART_MAIN);
    lv_obj_set_style_text_color(tab_btns, COLOR_WHITE, LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(tab_btns, COLOR_NEON_PINK, LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_text_font(tab_btns, FONT_SIZE_BODY, LV_PART_MAIN);

    /* Create game tabs */
    lv_obj_t *tab_checkers = lv_tabview_add_tab(tabview, "Checkers");
    lv_obj_t *tab_chess = lv_tabview_add_tab(tabview, "Chess");
    lv_obj_t *tab_connect4 = lv_tabview_add_tab(tabview, "Connect 4");

    lv_obj_set_style_bg_opa(tab_checkers, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(tab_chess, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(tab_connect4, LV_OPA_TRANSP, LV_PART_MAIN);

    lv_obj_clear_flag(tab_checkers, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(tab_chess, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(tab_connect4, LV_OBJ_FLAG_SCROLLABLE);

    create_checkers_tab(tab_checkers);
    create_chess_tab(tab_chess);
    create_connect4_tab(tab_connect4);

    /* Tab change event */
    lv_obj_add_event_cb(tabview, tab_changed_handler, LV_EVENT_VALUE_CHANGED, NULL);

    /* Initial board refresh */
    refresh_checkers_board();

    /* Bottom dock */
    ui_create_dock(scr_games);

    ESP_LOGI(TAG, "Games screen created");
}
