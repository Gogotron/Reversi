#ifndef BOARD_H
#define BOARD_H

#include <stddef.h>

/* Min/Max width board */
#define MIN_BOARD_SIZE 2
#define MAX_BOARD_SIZE 2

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

size_t board_size (const board_t* board);
disc_t board_player (const board_t* board);
void board_set_player (board_t*, const disc_t player);
disc_t board_get (const board_t* board, const size_t row, const size_t column);
void board_set (board_t* board, const disc_t disc, const size_t row, const size_t column);

#endif /* BOARD_H */
