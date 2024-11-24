#ifndef PLAYER_H
#define PLAYER_H

#include <board.h>


extern int player_timeout;


/* Initalizes the seed for all non-deterministic behaviour of the tactic
 * functions. It is safe to call this function multipl times, it only
 * initializes the seed on the first call. */
void initialize_seed ();


/* A player function `move_t (*player_func) (board_t *)` returns a chosen move
 * depending on the given board. */


/* Prompts the user for a move */
move_t human_player (board_t* board);


/* Returns a random move */
move_t random_player (board_t* board);


/* Returns the optimal move for a given board according to the minimax
 * algorithm. */
move_t minimax_player (board_t* board);


/* Returns the optimal move for a given board according to the minimax
 * algorithm, with alpha/beta optimization. */
move_t minimax_ab_player (board_t* board);


/* Returns the optimal move for a given board according to an iterative
 * deepening approach of the minimax algorithm.
 * Uses alpha/beta optimization. */
move_t minimax_iterative_deepening (board_t* board);


#endif /* PLAYER_H */
