#include "board.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include <err.h>


/* Internal board_t structure (hidden from the outside) */
struct board_t {
  size_t size;
  disc_t player;
  disc_t** board;
};


board_t* board_alloc (const size_t size, const disc_t player) {
  if (size % 2 != 0 || size < MIN_BOARD_SIZE || size > MAX_BOARD_SIZE)
    return NULL;

  board_t* board = malloc ( sizeof (board_t));
  if (board == NULL)
    return NULL;

  board->size = size;
  board->player = player;
  board->board = malloc (size * sizeof (disc_t*));
  if (board->board == NULL)
    goto free_board;

  size_t i;
  for (i = 0; i < size; i++) {
    board->board[i] = malloc (size * sizeof (disc_t));
    if (board->board[i] == NULL)
      goto free_board_board;
  }
  
  return board;

  free_board_board:
  for (size_t j = 0; j < i; j++)
    free (board->board[i]);
  free (board->board);
  free_board:
  free (board);
  return NULL;
}


void board_free (board_t* board) {
  if (board == NULL)
    return;
  for (size_t i = 0; i < board->size; i++)
    free (board->board[i]);
  free (board->board);
  free (board);
}


board_t* board_init (const size_t size) {
  board_t* board = board_alloc (size, BLACK_DISC);
  if (board == NULL)
    return NULL;

  for (size_t i = 0; i < size; i++)
    for (size_t j = 0; j < size; j++)
      board->board[i][j] = EMPTY_DISC;

  board->board[size / 2 - 1][size / 2 - 1] = WHITE_DISC;
  board->board[size / 2 - 1][size / 2    ] = BLACK_DISC;
  board->board[size / 2    ][size / 2 - 1] = BLACK_DISC;
  board->board[size / 2    ][size / 2    ] = WHITE_DISC;

  return board;
}


board_t* board_copy (const board_t* board) {
  if (board == NULL)
    return NULL;

  board_t* new_board = board_alloc (board->size, board->player);
  if (new_board == NULL)
    return NULL;

  for (size_t i = 0; i < board->size; i++)
    for (size_t j = 0; j < board->size; j++)
      new_board->board[i][j] = board->board[i][j];

  return new_board;
}


size_t board_size (const board_t* board) {
  if (board == NULL)
    return 0;
  return board->size;
}


disc_t board_player (const board_t* board) {
  if (board == NULL)
    return EMPTY_DISC;
  return board->player;
}


void board_set_player (board_t* board, const disc_t player) {
  if (board == NULL)
    return;
  board->player = player;
}


disc_t board_get (const board_t* board,
    const size_t row, const size_t column) {
  if (board == NULL || row >= board->size || column >= board->size)
    return EMPTY_DISC;
  return board->board[row][column];
}


void board_set (board_t* board, const disc_t disc,
    const size_t row, const size_t column) {
  if (board == NULL || row >= board->size || column >= board->size)
    return;
  board->board[row][column] = disc;
}


score_t board_score (const board_t* board) {
  score_t score = { 0, 0 };
  if (board == NULL)
    return score;

  for (size_t i = 0; i < board->size; i++)
    for (size_t j = 0; j < board->size; j++)
      switch (board->board[i][j]) {
        case BLACK_DISC:
          score.black++;
          break;

        case WHITE_DISC:
          score.white++;
          break;

        default:
      }
  return score;
}


/* -------------------------------------------------------------------------
   We first generate the board string, so that we may then write to `fd` the
   current player, the board, and the score. This allows us to only call
   `fprintf` once, making it trivial to return the number of written
   characters.

   The nxn-board is is written with an extra top row and an extra left column
   for numeric indices, and the columns are 2 characters wide. Taking into
   account the newline characters, we get that board must be held in a
   character grid of height n+1 and width (n+1)*2+1, with one final character
   available for the string terminator.

   `snprintf` allows us to format the 2 character wide columns directly into
   the `grid` string, while `index` keeps track of our position in `grid`. At
   the same time, we must check its return value for negative numbers,
   indicating an error.
   ------------------------------------------------------------------------- */
int board_print (const board_t* board, FILE* fd) {
  if (board == NULL)
    return -1;

  size_t size = board_size (board);
  char grid[(size + 1) * ((size + 1) * 2 + 1) + 1];
  size_t index = 0;
  grid[0] = ' '; grid[1] = ' ';
  index += 2;
  for (size_t column = 0; column < size; column++) {
    if (snprintf (grid + index, 3, " %c", (char) ('A' + column)) < 0)
      return -1;
    index += 2;
  }
  grid[index] = '\n';
  index++;
  for (size_t row = 0; row < size; row++) {
    if (snprintf (grid + index, 3, "%2ld", row + 1) < 0)
      return -1;
    index += 2;
    for (size_t column = 0; column < size; column++){
      if (snprintf (grid + index, 3, " %c", board_get (board, row, column))
          < 0)
        return -1;
      index += 2;
    }
    grid[index] = '\n';
    index++;
  }
  grid[index] = '\0';

  score_t score = board_score (board);
  int chars_printed = fprintf (fd,
      "'%c' player's turn.\n"
      "\n"
      "%s"
      "\n"
      "Score: '%c' = %d, '%c' = %d\n",
      board_player (board), grid,
      BLACK_DISC, score.black, WHITE_DISC, score.white);
  if (chars_printed == EOF)
    return -1;
  return chars_printed;
}
