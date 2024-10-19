#include "player.h"

#include <stdio.h>
#include <stdlib.h>

#include <err.h>
#include <limits.h>
#include <string.h>
#include <time.h>


#define DEFAULT_NAME "board.txt"
#define MAX_INPUT_LEN 3
#define MAX_DIGITS 2
#define LOWERCASE 0x20


static void save_game (board_t* board) {
  fputs("Give a filename to save the game (default: 'board.txt'): ", stdout);

  char* input = NULL;
  size_t buff_size = 0;
  ssize_t input_len = getline (&input, &buff_size, stdin);
  if (input_len == -1) {
    warnx ("couldn't read filename");
    free (input);
    return;
  }

  size_t name_len;
  if ((unsigned) input_len > strlen(DEFAULT_NAME)) {
    name_len = input_len + 1;
  } else
    name_len = strlen(DEFAULT_NAME) + 1;
  char filename[name_len];

  size_t j = 0;
  for (size_t i = 0; i < (unsigned) input_len; i++) {
    switch (input[i]) {
      case '\t':
      case ' ':
        break;

      default:
        filename[j] = input[i];
        j++;
    }
  }

  if (j == 0) {
    strncpy (filename, DEFAULT_NAME, strlen(DEFAULT_NAME) + 1);
  } else if (filename[j - 1] == '\n')
    filename[j - 1] = '\0';
  else
    filename[j] = '\0';

  FILE* fd = fopen (filename, "w");
  if (fd == NULL) {
    warnx ("couldn't open file");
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
  size_t size = board_size (board);

  while (true) {
    fputs ("Give your move (e.g. 'A5' or 'a5'), 'q' or 'Q' to quit: ", stdout);

    char input[MAX_INPUT_LEN + 1];
    char ch;
    size_t len;
    ch = fgetc (stdin);
    for (len = 0; len < MAX_INPUT_LEN && ch != '\n' && ch != EOF; len++) {
      input[len] = ch;
      ch = fgetc (stdin);
    }
    input[len] = '\0';

    if (len == 0 && ch == EOF) {
      fputs ("No stdin.\n", stdout);
      break;
    }

    if (ch != '\n' && ch != EOF) {
      while (ch != '\n' && ch != EOF)
        ch = fgetc (stdin);
      fputs ("Input too big. Wrong input, try again!\n", stdout);
      continue;
    }

    if (len == 1 && (input[0] | LOWERCASE) == 'q')
      break;

    char column;
    char row_digits[MAX_DIGITS + 1];
    int matches = sscanf (input, "%c%2[0-9]", &column, row_digits);
    if (matches < 2) {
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
  while ((ch = getc (stdin)) == ' ' || ch == '\t');

  if (ch != '\n' && ch != EOF) {
    char ch_next = getc (stdin);
    if ((ch | LOWERCASE) == 'y' && (ch_next == '\n' || ch_next == EOF))
      save_game (board);
  }

  board_set_player (board, EMPTY_DISC);
  return (move_t) { size, size };
}


move_t random_player (board_t* board) {
  if (board == NULL)
    return (move_t) { MAX_BOARD_SIZE, MAX_BOARD_SIZE };

  size_t count = board_count_player_moves (board);
  if (count == 0) {
    board_set_player (board, EMPTY_DISC);
    size_t size = board_size (board);
    return (move_t) { size, size };
  }

  static bool seed_initialized = false;
  if (!seed_initialized) {
    srand(time(NULL));
    seed_initialized = true;
  }

  move_t move;
  int r = rand () % count;
  for (int i = 0; i <= r; i++)
    move = board_next_move (board);
  return move;
}


static int score_heuristic (board_t* board, disc_t player) {
  score_t score = board_score (board);
  if (player == WHITE_DISC)
    return score.white - score.black;
  return score.black - score.white;
}


static int max (board_t* board, disc_t player, unsigned int depth);

static int min (board_t* board, disc_t player, unsigned int depth) {
  if (depth == 0)
    return score_heuristic (board, player);
  depth--;

  size_t move_count = board_count_player_moves (board);
  int worst_move_heu = INT_MAX;
  for (size_t i = 0; i < move_count; i++) {
    move_t move = board_next_move (board);

    board_t* next_board = board_copy (board);
    if (next_board == NULL) { continue; }
    board_play (next_board, move);

    disc_t next_player = board_player (next_board);
    int heu;
    if (next_player == EMPTY_DISC)
      heu =  score_heuristic (next_board, player);
    else if (next_player == player)
      heu = max (next_board, player, depth);
    else
      heu = min (next_board, player, depth);

    if (heu < worst_move_heu)
      worst_move_heu = heu;

    board_free (next_board);
  }

  return worst_move_heu;
}


static int max (board_t* board, disc_t player, unsigned int depth) {
  if (depth == 0)
    return score_heuristic (board, player);
  depth--;

  size_t move_count = board_count_player_moves (board);
  int best_move_heu = INT_MIN;
  for (size_t i = 0; i < move_count; i++) {
    move_t move = board_next_move (board);

    board_t* next_board = board_copy (board);
    if (next_board == NULL) { continue; }
    board_play (next_board, move);

    disc_t next_player = board_player (next_board);
    int heu;
    if (next_player == EMPTY_DISC)
      heu =  score_heuristic (next_board, player);
    else if (next_player == player)
      heu = max (next_board, player, depth);
    else
      heu = min (next_board, player, depth);

    if (heu > best_move_heu)
      best_move_heu = heu;

    board_free (next_board);
  }

  return best_move_heu;
}


move_t minimax_player (board_t* board) {
  disc_t player;
  switch (board_player (board)) {
    case WHITE_DISC:
      player = WHITE_DISC;
      break;

    case BLACK_DISC:
      player = BLACK_DISC;
      break;

    default:
      size_t size = board_size (board);
      return (move_t) { size, size };
  }

  size_t move_count = board_count_player_moves (board);
  if (move_count == 0) {
    size_t size = board_size (board);
    return (move_t) { size, size };
  }

  move_t best_move;
  int best_move_heu = INT_MIN;
  for (size_t i = 0; i < move_count; i++) {
    move_t move = board_next_move (board);

    board_t* next_board = board_copy (board);
    if (next_board == NULL) { continue; }
    board_play (next_board, move);

    disc_t next_player = board_player (next_board);
    int heu;
    if (next_player == EMPTY_DISC)
      heu =  score_heuristic (next_board, player);
    else if (next_player == player)
      heu = max (next_board, player, 4);
    else
      heu = min (next_board, player, 4);

    if (heu >= best_move_heu) {
      best_move = move;
      best_move_heu = heu;
    }

    board_free (next_board);
  }

  return best_move;
}


move_t (*tactics[NUMBER_OF_TACTICS]) (board_t*) = {
  human_player, random_player, minimax_player
};
