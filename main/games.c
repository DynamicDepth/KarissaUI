/**
 * @file games.c
 * @brief Game logic implementation for Chess, Checkers, and Connect 4
 * Two-player local games with simplified rule sets
 */

#include "games.h"
#include "esp_log.h"
#include <string.h>
#include <stdlib.h>

static const char *TAG = "games";

/* ==================== CHECKERS ==================== */

void checkers_init(checkers_state_t *state)
{
    if (state == NULL) return;

    memset(state, 0, sizeof(checkers_state_t));
    state->red_turn = true;
    state->selected_row = -1;
    state->selected_col = -1;
    state->game_over = false;

    /* Set up red pieces (top 3 rows) */
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 8; col++) {
            if ((row + col) % 2 == 1) {
                state->board[row][col] = CHECKER_RED;
            }
        }
    }

    /* Set up black pieces (bottom 3 rows) */
    for (int row = 5; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if ((row + col) % 2 == 1) {
                state->board[row][col] = CHECKER_BLACK;
            }
        }
    }

    ESP_LOGI(TAG, "Checkers game initialized");
}

static bool checkers_is_own_piece(const checkers_state_t *state, checker_piece_t piece)
{
    if (state->red_turn) {
        return (piece == CHECKER_RED || piece == CHECKER_RED_KING);
    } else {
        return (piece == CHECKER_BLACK || piece == CHECKER_BLACK_KING);
    }
}

static bool checkers_is_enemy_piece(const checkers_state_t *state, checker_piece_t piece)
{
    if (state->red_turn) {
        return (piece == CHECKER_BLACK || piece == CHECKER_BLACK_KING);
    } else {
        return (piece == CHECKER_RED || piece == CHECKER_RED_KING);
    }
}

bool checkers_is_valid_move(const checkers_state_t *state,
                            int8_t from_row, int8_t from_col,
                            int8_t to_row, int8_t to_col)
{
    if (state == NULL || state->game_over) return false;

    /* Bounds check */
    if (from_row < 0 || from_row > 7 || from_col < 0 || from_col > 7 ||
        to_row < 0 || to_row > 7 || to_col < 0 || to_col > 7) {
        return false;
    }

    checker_piece_t piece = state->board[from_row][from_col];

    /* Must move own piece */
    if (!checkers_is_own_piece(state, piece)) {
        return false;
    }

    /* Destination must be empty */
    if (state->board[to_row][to_col] != CHECKER_EMPTY) {
        return false;
    }

    int row_diff = to_row - from_row;
    int col_diff = abs(to_col - from_col);

    /* Check direction (non-kings can only move forward) */
    bool is_king = (piece == CHECKER_RED_KING || piece == CHECKER_BLACK_KING);
    if (!is_king) {
        if (piece == CHECKER_RED && row_diff <= 0) return false;
        if (piece == CHECKER_BLACK && row_diff >= 0) return false;
    }

    /* Simple move (diagonal by 1) */
    if (abs(row_diff) == 1 && col_diff == 1) {
        return true;
    }

    /* Jump move (diagonal by 2, capturing enemy) */
    if (abs(row_diff) == 2 && col_diff == 2) {
        int mid_row = (from_row + to_row) / 2;
        int mid_col = (from_col + to_col) / 2;
        checker_piece_t mid_piece = state->board[mid_row][mid_col];
        return checkers_is_enemy_piece(state, mid_piece);
    }

    return false;
}

bool checkers_make_move(checkers_state_t *state,
                        int8_t from_row, int8_t from_col,
                        int8_t to_row, int8_t to_col)
{
    if (!checkers_is_valid_move(state, from_row, from_col, to_row, to_col)) {
        return false;
    }

    checker_piece_t piece = state->board[from_row][from_col];
    int row_diff = abs(to_row - from_row);

    /* Move piece */
    state->board[to_row][to_col] = piece;
    state->board[from_row][from_col] = CHECKER_EMPTY;

    /* Handle capture */
    if (row_diff == 2) {
        int mid_row = (from_row + to_row) / 2;
        int mid_col = (from_col + to_col) / 2;
        state->board[mid_row][mid_col] = CHECKER_EMPTY;
    }

    /* King promotion */
    if (to_row == 7 && piece == CHECKER_RED) {
        state->board[to_row][to_col] = CHECKER_RED_KING;
    } else if (to_row == 0 && piece == CHECKER_BLACK) {
        state->board[to_row][to_col] = CHECKER_BLACK_KING;
    }

    /* Switch turns */
    state->red_turn = !state->red_turn;

    /* Check for game over */
    checkers_check_game_over(state);

    return true;
}

bool checkers_check_game_over(checkers_state_t *state)
{
    if (state == NULL) return true;

    int red_count = 0, black_count = 0;

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            checker_piece_t p = state->board[row][col];
            if (p == CHECKER_RED || p == CHECKER_RED_KING) red_count++;
            if (p == CHECKER_BLACK || p == CHECKER_BLACK_KING) black_count++;
        }
    }

    if (red_count == 0) {
        state->game_over = true;
        state->red_wins = false;
        return true;
    }
    if (black_count == 0) {
        state->game_over = true;
        state->red_wins = true;
        return true;
    }

    return false;
}

const char *checkers_get_piece_symbol(checker_piece_t piece)
{
    switch (piece) {
        case CHECKER_RED:       return "r";
        case CHECKER_RED_KING:  return "R";
        case CHECKER_BLACK:     return "b";
        case CHECKER_BLACK_KING: return "B";
        default:                return "";
    }
}

/* ==================== CHESS ==================== */

void chess_init(chess_state_t *state)
{
    if (state == NULL) return;

    memset(state, 0, sizeof(chess_state_t));
    state->white_turn = true;
    state->selected_row = -1;
    state->selected_col = -1;
    state->game_over = false;

    /* Black pieces (row 0) */
    state->board[0][0] = CHESS_BLACK_ROOK;
    state->board[0][1] = CHESS_BLACK_KNIGHT;
    state->board[0][2] = CHESS_BLACK_BISHOP;
    state->board[0][3] = CHESS_BLACK_QUEEN;
    state->board[0][4] = CHESS_BLACK_KING;
    state->board[0][5] = CHESS_BLACK_BISHOP;
    state->board[0][6] = CHESS_BLACK_KNIGHT;
    state->board[0][7] = CHESS_BLACK_ROOK;

    /* Black pawns (row 1) */
    for (int col = 0; col < 8; col++) {
        state->board[1][col] = CHESS_BLACK_PAWN;
    }

    /* White pawns (row 6) */
    for (int col = 0; col < 8; col++) {
        state->board[6][col] = CHESS_WHITE_PAWN;
    }

    /* White pieces (row 7) */
    state->board[7][0] = CHESS_WHITE_ROOK;
    state->board[7][1] = CHESS_WHITE_KNIGHT;
    state->board[7][2] = CHESS_WHITE_BISHOP;
    state->board[7][3] = CHESS_WHITE_QUEEN;
    state->board[7][4] = CHESS_WHITE_KING;
    state->board[7][5] = CHESS_WHITE_BISHOP;
    state->board[7][6] = CHESS_WHITE_KNIGHT;
    state->board[7][7] = CHESS_WHITE_ROOK;

    ESP_LOGI(TAG, "Chess game initialized");
}

bool chess_is_current_player_piece(const chess_state_t *state, chess_piece_t piece)
{
    if (piece == CHESS_EMPTY) return false;

    bool is_white = (piece >= CHESS_WHITE_PAWN && piece <= CHESS_WHITE_KING);
    return state->white_turn == is_white;
}

static bool chess_is_enemy_piece(const chess_state_t *state, chess_piece_t piece)
{
    if (piece == CHESS_EMPTY) return false;

    bool is_white = (piece >= CHESS_WHITE_PAWN && piece <= CHESS_WHITE_KING);
    return state->white_turn != is_white;
}

static bool chess_path_clear(const chess_state_t *state,
                             int8_t from_row, int8_t from_col,
                             int8_t to_row, int8_t to_col)
{
    int row_step = 0, col_step = 0;

    if (to_row > from_row) row_step = 1;
    else if (to_row < from_row) row_step = -1;

    if (to_col > from_col) col_step = 1;
    else if (to_col < from_col) col_step = -1;

    int row = from_row + row_step;
    int col = from_col + col_step;

    while (row != to_row || col != to_col) {
        if (state->board[row][col] != CHESS_EMPTY) {
            return false;
        }
        row += row_step;
        col += col_step;
    }

    return true;
}

bool chess_is_valid_move(const chess_state_t *state,
                         int8_t from_row, int8_t from_col,
                         int8_t to_row, int8_t to_col)
{
    if (state == NULL || state->game_over) return false;

    /* Bounds check */
    if (from_row < 0 || from_row > 7 || from_col < 0 || from_col > 7 ||
        to_row < 0 || to_row > 7 || to_col < 0 || to_col > 7) {
        return false;
    }

    chess_piece_t piece = state->board[from_row][from_col];
    chess_piece_t target = state->board[to_row][to_col];

    /* Must move own piece */
    if (!chess_is_current_player_piece(state, piece)) {
        return false;
    }

    /* Cannot capture own piece */
    if (chess_is_current_player_piece(state, target)) {
        return false;
    }

    int row_diff = to_row - from_row;
    int col_diff = to_col - from_col;
    int abs_row = abs(row_diff);
    int abs_col = abs(col_diff);

    /* Simplified movement rules */
    switch (piece) {
        case CHESS_WHITE_PAWN:
            if (col_diff == 0 && target == CHESS_EMPTY) {
                if (row_diff == -1) return true;
                if (row_diff == -2 && from_row == 6 &&
                    state->board[5][from_col] == CHESS_EMPTY) return true;
            }
            if (abs_col == 1 && row_diff == -1 && chess_is_enemy_piece(state, target)) {
                return true;
            }
            return false;

        case CHESS_BLACK_PAWN:
            if (col_diff == 0 && target == CHESS_EMPTY) {
                if (row_diff == 1) return true;
                if (row_diff == 2 && from_row == 1 &&
                    state->board[2][from_col] == CHESS_EMPTY) return true;
            }
            if (abs_col == 1 && row_diff == 1 && chess_is_enemy_piece(state, target)) {
                return true;
            }
            return false;

        case CHESS_WHITE_ROOK:
        case CHESS_BLACK_ROOK:
            if (row_diff == 0 || col_diff == 0) {
                return chess_path_clear(state, from_row, from_col, to_row, to_col);
            }
            return false;

        case CHESS_WHITE_KNIGHT:
        case CHESS_BLACK_KNIGHT:
            return (abs_row == 2 && abs_col == 1) || (abs_row == 1 && abs_col == 2);

        case CHESS_WHITE_BISHOP:
        case CHESS_BLACK_BISHOP:
            if (abs_row == abs_col && abs_row > 0) {
                return chess_path_clear(state, from_row, from_col, to_row, to_col);
            }
            return false;

        case CHESS_WHITE_QUEEN:
        case CHESS_BLACK_QUEEN:
            if (row_diff == 0 || col_diff == 0 || abs_row == abs_col) {
                return chess_path_clear(state, from_row, from_col, to_row, to_col);
            }
            return false;

        case CHESS_WHITE_KING:
        case CHESS_BLACK_KING:
            return (abs_row <= 1 && abs_col <= 1 && (abs_row + abs_col) > 0);

        default:
            return false;
    }
}

bool chess_make_move(chess_state_t *state,
                     int8_t from_row, int8_t from_col,
                     int8_t to_row, int8_t to_col)
{
    if (!chess_is_valid_move(state, from_row, from_col, to_row, to_col)) {
        return false;
    }

    chess_piece_t piece = state->board[from_row][from_col];
    chess_piece_t captured = state->board[to_row][to_col];

    /* Move piece */
    state->board[to_row][to_col] = piece;
    state->board[from_row][from_col] = CHESS_EMPTY;

    /* Pawn promotion (simplified: always promote to queen) */
    if (piece == CHESS_WHITE_PAWN && to_row == 0) {
        state->board[to_row][to_col] = CHESS_WHITE_QUEEN;
    }
    if (piece == CHESS_BLACK_PAWN && to_row == 7) {
        state->board[to_row][to_col] = CHESS_BLACK_QUEEN;
    }

    /* Check if king was captured (simplified win condition) */
    if (captured == CHESS_WHITE_KING || captured == CHESS_BLACK_KING) {
        state->game_over = true;
        state->white_wins = (captured == CHESS_BLACK_KING);
    }

    /* Switch turns */
    state->white_turn = !state->white_turn;

    return true;
}

bool chess_check_game_over(chess_state_t *state)
{
    if (state == NULL) return true;

    bool white_king = false, black_king = false;

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if (state->board[row][col] == CHESS_WHITE_KING) white_king = true;
            if (state->board[row][col] == CHESS_BLACK_KING) black_king = true;
        }
    }

    if (!white_king) {
        state->game_over = true;
        state->white_wins = false;
        return true;
    }
    if (!black_king) {
        state->game_over = true;
        state->white_wins = true;
        return true;
    }

    return false;
}

const char *chess_get_piece_symbol(chess_piece_t piece)
{
    switch (piece) {
        case CHESS_WHITE_PAWN:   return "P";
        case CHESS_WHITE_ROOK:   return "R";
        case CHESS_WHITE_KNIGHT: return "N";
        case CHESS_WHITE_BISHOP: return "B";
        case CHESS_WHITE_QUEEN:  return "Q";
        case CHESS_WHITE_KING:   return "K";
        case CHESS_BLACK_PAWN:   return "p";
        case CHESS_BLACK_ROOK:   return "r";
        case CHESS_BLACK_KNIGHT: return "n";
        case CHESS_BLACK_BISHOP: return "b";
        case CHESS_BLACK_QUEEN:  return "q";
        case CHESS_BLACK_KING:   return "k";
        default:                 return "";
    }
}

/* ==================== CONNECT 4 ==================== */

void connect4_init(connect4_state_t *state)
{
    if (state == NULL) return;

    memset(state, 0, sizeof(connect4_state_t));
    state->red_turn = true;
    state->game_over = false;
    state->is_draw = false;

    ESP_LOGI(TAG, "Connect 4 game initialized");
}

bool connect4_can_drop(const connect4_state_t *state, int8_t col)
{
    if (state == NULL || state->game_over) return false;
    if (col < 0 || col > 6) return false;

    return state->board[0][col] == C4_EMPTY;
}

int8_t connect4_drop_piece(connect4_state_t *state, int8_t col)
{
    if (!connect4_can_drop(state, col)) {
        return -1;
    }

    /* Find lowest empty row */
    int8_t row;
    for (row = 5; row >= 0; row--) {
        if (state->board[row][col] == C4_EMPTY) {
            break;
        }
    }

    if (row < 0) return -1;

    /* Place piece */
    state->board[row][col] = state->red_turn ? C4_RED : C4_YELLOW;

    /* Check for winner */
    connect4_check_game_over(state);

    /* Switch turns */
    if (!state->game_over) {
        state->red_turn = !state->red_turn;
    }

    return row;
}

static bool connect4_check_line(const connect4_state_t *state,
                                int8_t row, int8_t col,
                                int8_t row_dir, int8_t col_dir)
{
    connect4_cell_t cell = state->board[row][col];
    if (cell == C4_EMPTY) return false;

    for (int i = 1; i < 4; i++) {
        int8_t r = row + i * row_dir;
        int8_t c = col + i * col_dir;

        if (r < 0 || r > 5 || c < 0 || c > 6) return false;
        if (state->board[r][c] != cell) return false;
    }

    return true;
}

bool connect4_check_game_over(connect4_state_t *state)
{
    if (state == NULL) return true;

    /* Check for winner */
    for (int8_t row = 0; row < 6; row++) {
        for (int8_t col = 0; col < 7; col++) {
            /* Horizontal */
            if (col <= 3 && connect4_check_line(state, row, col, 0, 1)) {
                state->game_over = true;
                state->red_wins = (state->board[row][col] == C4_RED);
                return true;
            }
            /* Vertical */
            if (row <= 2 && connect4_check_line(state, row, col, 1, 0)) {
                state->game_over = true;
                state->red_wins = (state->board[row][col] == C4_RED);
                return true;
            }
            /* Diagonal down-right */
            if (row <= 2 && col <= 3 && connect4_check_line(state, row, col, 1, 1)) {
                state->game_over = true;
                state->red_wins = (state->board[row][col] == C4_RED);
                return true;
            }
            /* Diagonal up-right */
            if (row >= 3 && col <= 3 && connect4_check_line(state, row, col, -1, 1)) {
                state->game_over = true;
                state->red_wins = (state->board[row][col] == C4_RED);
                return true;
            }
        }
    }

    /* Check for draw (board full) */
    bool full = true;
    for (int col = 0; col < 7; col++) {
        if (state->board[0][col] == C4_EMPTY) {
            full = false;
            break;
        }
    }

    if (full) {
        state->game_over = true;
        state->is_draw = true;
        return true;
    }

    return false;
}

const char *connect4_get_cell_symbol(connect4_cell_t cell)
{
    switch (cell) {
        case C4_RED:    return "R";
        case C4_YELLOW: return "Y";
        default:        return " ";
    }
}

/* ==================== COMMON ==================== */

const char *games_get_name(game_type_t game)
{
    static const char *names[] = {
        "Checkers",
        "Chess",
        "Connect 4"
    };

    if (game >= GAME_COUNT) {
        return "Unknown";
    }

    return names[game];
}
