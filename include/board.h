#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>


/* Min/Max width board */
#define MIN_BOARD_SIZE 2
#define MAX_BOARD_SIZE 10


/* Board discs */
typedef enum {
  BLACK_DISC = 'X',
  WHITE_DISC = 'O',
  EMPTY_DISC = '_',
  HINT_DISC = '*'
} disc_t;


/* A move in the reversi game */
typedef struct {
  size_t row;
  size_t column;
} move_t;


/* Store the score of a game */
typedef struct {
  unsigned short black;
  unsigned short white;
} score_t;


/* Reversi board (forward declaration to hide implementation) */
typedef struct board_t board_t;


/* Creates a board of size `size` and returns a pointer to it, or NULL if
 * something wrong happened */
board_t* board_alloc (const size_t size, const disc_t player);


/* Free the memory of board */
void board_free (board_t* board);


/* Initialize all the squares of a new board as a starting game */
board_t* board_init (const size_t size);


/* Returns a copy of the given board. */
board_t* board_copy (const board_t* board);


/* Returns the size of the board */
size_t board_size (const board_t* board);


/* Return's whichever player's turn it is */
disc_t board_player (const board_t* board);


/* Sets whose turn it is */
void board_set_player (board_t*, const disc_t player);


/* Returns the disc at the requested location on the board */
disc_t board_get (const board_t* board, const size_t row, const size_t column);


/* Places a disc on the desired location on the board */
void board_set (board_t* board, const disc_t disc,
                const size_t row, const size_t column);


/* Returns the score of the game */
score_t board_score (const board_t* board);


/* Prints the current state of the game */
int board_print (const board_t* board, FILE* fd);


/* Computes and counts the number of moves available t the current player */
size_t board_count_player_moves (board_t* board);


/* Checks if a given move can be executed by the current player of a board */
bool board_is_move_valid (const board_t* board, const move_t move);


/* Executes a given move on a board */
bool board_play (board_t* board, const move_t move);


/* Cycles through the available moves */
move_t board_next_move (board_t* board);


/* Calculates the advantage of the given player according to the "frontiers"
 * metric (discs neighbouring empty spaces). That is, how many more frontier
 * discs does the given player have than their opponent. */
int board_frontiers (const board_t* board, const disc_t player);


/* Calculates the advantage of the given player according to the "stable"
 * metric (discs that cannot be flipped). That is, how many more stable discs
 * does the given player have than their opponent. */
int board_stable (board_t* board, const disc_t player);


/* Calculates the advantage of the given player according to the "mobility"
 * metric. That is, how many more available moves does the given player have
 * than their opponent. */
int board_mobility (board_t* board, const disc_t player);


/* Calculates the disadvantage of the given player according to the "unstable"
 * metric. That is, how many more discs that can be immediately flipped does
 * the given player have than their opponent. */
int board_unstable (board_t* board, const disc_t player);

#endif /* BOARD_H */
