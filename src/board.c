#include "board.h"

#include <stdlib.h>


/* Internal board_t structure (hiden from the outside) */
struct board_t {
  size_t size;
  disc_t player;
  disc_t** board;
};


board_t* board_alloc (const size_t size, const disc_t player) {
  board_t* board = malloc ( sizeof (board_t));
  if (board == NULL) goto alloc_failed;

  board->size = size;
  board->player = player;
  board->board = calloc (size, sizeof (disc_t*));
  if (board->board == NULL) goto free_board;
  size_t i;
  for (i = 0; i < size; i++) {
    board->board[i] = malloc (size * sizeof (disc_t));
    if (board->board[i] == NULL) goto free_board_board;
  }
  
  return board;

  free_board_board:
  for (size_t j = 0; j < i; j++)
    free (board->board[i]);
  free (board->board);
  free_board:
  free (board);
  alloc_failed:
  return NULL;
}


void board_free (board_t* board) {
  for (size_t i = 0; i < board->size; i++)
    free (board->board[i]);
  free (board->board);
  free (board);
}

board_t* board_init (const size_t size) {
  board_t* board = board_alloc (size, BLACK_DISC);
  if (board == NULL) return NULL;

  for (size_t i = 0; i < size; i++)
    for (size_t j = 0; j < size; j++)
      board->board[i][j] = EMPTY_DISC;

  board->board[size / 2 - 1][size / 2 - 1] = WHITE_DISC;
  board->board[size / 2 - 1][size / 2]     = BLACK_DISC;
  board->board[size / 2]    [size / 2 - 1] = BLACK_DISC;
  board->board[size / 2]    [size / 2]     = WHITE_DISC;

  return board;
}

board_t* board_copy (const board_t* board) {
  board_t* new_board = board_alloc (board->size, board->player);
  if (new_board == NULL) return NULL;

  for (size_t i = 0; i < board->size; i++)
    for (size_t j = 0; j < board->size; j++)
      new_board->board[i][j] = board->board[i][j];

  return new_board;
}

size_t board_size (const board_t* board) {
  return board->size;
}

disc_t board_player (const board_t* board) {
  return board->player;
}

void board_set_player (board_t* board, const disc_t player) {
  board->player = player;
}

disc_t board_get (const board_t* board, const size_t row, const size_t column) {
  if (row >= board->size || column >= board->size)
    return EMPTY_DISC;
  return board->board[row][column];
}

void board_set (board_t* board, const disc_t disc, const size_t row, const size_t column) {
  if (row < board->size && column < board->size)
    board->board[row][column] = disc;
}
