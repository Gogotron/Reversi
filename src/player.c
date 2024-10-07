#include "player.h"

#include <stdlib.h>

#include <err.h>


#define UNUSED __attribute__((unused))


move_t random_player (board_t* board) {
  move_t move = { 0, 0 };
  if (board == NULL)
    return move;

  size_t n = board_count_player_moves (board);
  int r = rand () % n;
  for (int i = 0; i < r; i++)
    move = board_next_move (board);
  return move;
}


UNUSED static void save_game (board_t* board) {
  char* filename = "board.txt";
  /* TODO: query for filename */

  FILE* fd = fopen (filename, "w");
  if (fd == NULL) {
    warn ("couldn't open file");
    return;
  }

  if (fputc (board_player (board), fd) == EOF)
    goto write_error;
  size_t size = board_size (board);
  for (size_t row = 0; row < size; row++) {
    if (fputc ('\n', fd) == EOF)
      goto write_error;
    for (size_t column = 0; column < size; column++)
      if (fputc (board_get (board, row, column), fd) == EOF)
        goto write_error;
  }
  fclose (fd);
  return;

  write_error:
  warn ("error writing to file");
  fclose (fd);
  return;
}
