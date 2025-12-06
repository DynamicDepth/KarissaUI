/**
 * @file games.h
 * @brief Game logic for Chess, Checkers, and Connect 4
 */

#ifndef GAMES_H
#define GAMES_H

#include "karissa_types.h"

/* ========== Checkers ========== */

/**
 * @brief Initialize a new checkers game
 * @param state Pointer to checkers state
 */
void checkers_init(checkers_state_t *state);

/**
 * @brief Check if a move is valid
 * @param state Current game state
 * @param from_row Source row
 * @param from_col Source column
 * @param to_row Destination row
 * @param to_col Destination column
 * @return true if move is valid
 */
bool checkers_is_valid_move(const checkers_state_t *state,
                            int8_t from_row, int8_t from_col,
                            int8_t to_row, int8_t to_col);

/**
 * @brief Execute a move
 * @param state Game state to modify
 * @param from_row Source row
 * @param from_col Source column
 * @param to_row Destination row
 * @param to_col Destination column
 * @return true if move was executed
 */
bool checkers_make_move(checkers_state_t *state,
                        int8_t from_row, int8_t from_col,
                        int8_t to_row, int8_t to_col);

/**
 * @brief Check if game is over
 * @param state Current game state
 * @return true if game has ended
 */
bool checkers_check_game_over(checkers_state_t *state);

/**
 * @brief Get piece symbol for display
 * @param piece Piece type
 * @return Symbol string
 */
const char *checkers_get_piece_symbol(checker_piece_t piece);

/* ========== Chess ========== */

/**
 * @brief Initialize a new chess game
 * @param state Pointer to chess state
 */
void chess_init(chess_state_t *state);

/**
 * @brief Check if a move is valid (simplified rules)
 * @param state Current game state
 * @param from_row Source row
 * @param from_col Source column
 * @param to_row Destination row
 * @param to_col Destination column
 * @return true if move is valid
 */
bool chess_is_valid_move(const chess_state_t *state,
                         int8_t from_row, int8_t from_col,
                         int8_t to_row, int8_t to_col);

/**
 * @brief Execute a move
 * @param state Game state to modify
 * @param from_row Source row
 * @param from_col Source column
 * @param to_row Destination row
 * @param to_col Destination column
 * @return true if move was executed
 */
bool chess_make_move(chess_state_t *state,
                     int8_t from_row, int8_t from_col,
                     int8_t to_row, int8_t to_col);

/**
 * @brief Check if game is over (king captured)
 * @param state Current game state
 * @return true if game has ended
 */
bool chess_check_game_over(chess_state_t *state);

/**
 * @brief Get piece symbol for display
 * @param piece Piece type
 * @return Unicode symbol string
 */
const char *chess_get_piece_symbol(chess_piece_t piece);

/**
 * @brief Check if piece belongs to current player
 * @param state Current game state
 * @param piece Piece to check
 * @return true if piece belongs to current player
 */
bool chess_is_current_player_piece(const chess_state_t *state, chess_piece_t piece);

/* ========== Connect 4 ========== */

/**
 * @brief Initialize a new Connect 4 game
 * @param state Pointer to Connect 4 state
 */
void connect4_init(connect4_state_t *state);

/**
 * @brief Check if a column can accept a piece
 * @param state Current game state
 * @param col Column to check (0-6)
 * @return true if column has space
 */
bool connect4_can_drop(const connect4_state_t *state, int8_t col);

/**
 * @brief Drop a piece in a column
 * @param state Game state to modify
 * @param col Column to drop in (0-6)
 * @return Row where piece landed, or -1 if invalid
 */
int8_t connect4_drop_piece(connect4_state_t *state, int8_t col);

/**
 * @brief Check for a winner
 * @param state Current game state
 * @return true if there's a winner or draw
 */
bool connect4_check_game_over(connect4_state_t *state);

/**
 * @brief Get cell symbol for display
 * @param cell Cell type
 * @return Symbol string
 */
const char *connect4_get_cell_symbol(connect4_cell_t cell);

/* ========== Common ========== */

/**
 * @brief Get game name as string
 * @param game The game type
 * @return Game name string
 */
const char *games_get_name(game_type_t game);

#endif /* GAMES_H */
