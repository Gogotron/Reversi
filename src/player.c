#include "player.h"

#include <stdlib.h>

#include <err.h>


#define LOWERCASE 0x20


static void save_game (board_t* board) {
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
      if (fprintf (fd, "%c ", board_get (board, row, column)) == EOF)
        goto write_error;
  }
  fclose (fd);
  return;

  write_error:
  warn ("error writing to file");
  fclose (fd);
  return;
}


move_t human_player (board_t* board) {
  board_print (board, stdout);

  char input[5];
  char column;
  char row_digits[3];
  char end;
  size_t size = board_size (board);
  while (true) {
    fputs ("Give your move (e.g. 'A5' or 'a5'), 'q' or 'Q' to quit: ", stdout);
    if (fgets (input, 5, stdin) == NULL)
      break;
    if ((input[0] | LOWERCASE) == 'q' && input[1] == '\n') {
      puts("QUIT");
      break;
    }

    int matches = sscanf (input, "%c%2[0-9]%c", &column, row_digits, &end);
    if (matches < 3 || end != '\n') {
      fputs ("Malformed input. Wrong input, try again!\n", stdout);
      continue;
    }
    column |= LOWERCASE;
    if (column < 'a' || column >= 'a' + (int) size) {
      fputs ("Column out of bounds. Wrong input, try again!\n", stdout);
      continue;
    }
    size_t row;
    if (row_digits[0] == '0' && row_digits[1] != '\0') {
      fputs ("Malformed row. Wrong input, try again!\n", stdout);
      continue;
    }
    row = strtol (row_digits, NULL, 10);
    if (row > size) {
      fputs ("Row out of bounds. Wrong input, try again!\n", stdout);
      continue;
    }
    move_t move = { row - 1, column - 'a' };
    if (!board_is_move_valid (board, move)) {
      fputs ("This move is invalid. Wrong input, try again!\n", stdout);
      continue;
    }
    return move;
  }

  fputs("Quitting, do you want to save this game (y/N)? ", stdout);
  char ch;
  while ((ch = getc (stdin)) == ' ');
  ch |= LOWERCASE;
  if (ch == 'y')
    save_game (board);

  board_set_player (board, EMPTY_DISC);
  return (move_t) { size, size };
}


move_t random_player (board_t* board) {
  if (board == NULL)
    return (move_t) { MAX_BOARD_SIZE, MAX_BOARD_SIZE };

  size_t count = board_count_player_moves (board);
  if (count == 0) {
    size_t size = board_size (board);
    return (move_t) { size, size };
  }

  move_t move;
  int r = rand () % count;
  for (int i = 0; i <= r; i++)
    move = board_next_move (board);
  return move;
}


move_t minimax_player (board_t* board) {
  return random_player (board);
}


move_t (*tactics[NUMBER_OF_TACTICS]) (board_t*) = {
  human_player, random_player, minimax_player
};
