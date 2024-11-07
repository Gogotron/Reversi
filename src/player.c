#include "player.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <ctype.h>
#include <err.h>
#include <limits.h>
#include <string.h>
#include <time.h>


#define DEFAULT_NAME "board.txt"
#define LOWERCASE 0x20
#define DEFAULT_TIMEOUT 5


int player_timeout = DEFAULT_TIMEOUT;


static void save_game (board_t* board) {
  fputs ("Give a filename to save the game (default: 'board.txt'): ", stdout);

  FILE* fd;
  char* filename = NULL;
  size_t buff_size = 0;
  ssize_t input_len = getline (&filename, &buff_size, stdin);
  if (input_len == -1)
    fd = fopen (DEFAULT_NAME, "w");
  else {
    ssize_t spaces;
    for (spaces = 0; spaces < input_len; spaces++)
      if (!isspace(filename[spaces]))
        break;

    if (spaces >= input_len)
      fd = fopen (DEFAULT_NAME, "w");
    else {
      if (filename[input_len - 1] == '\n')
        filename[input_len - 1] = '\0';
      fd = fopen (filename + spaces, "w");
    }
  }
  free (filename);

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
  if (board == NULL)
    return (move_t) { MAX_BOARD_SIZE, MAX_BOARD_SIZE };

  size_t move_count = board_count_player_moves (board);
  size_t size = board_size (board);
  if (move_count == 0) {
    board_set_player (board, EMPTY_DISC);
    return (move_t) { size, size };
  }

  if (move_count == 1)
    return board_next_move (board);

  board_print (board, stdout);

  while (true) {
    fputs ("Give your move (e.g. 'A5' or 'a5'), 'q' or 'Q' to quit: ", stdout);

    char* line = NULL;
    size_t line_size = 0;
    ssize_t input_len = getline (&line, &line_size, stdin);
    if (input_len == -1) {
      free (line);
      goto eof;
    }

    int scan_len = 0;
    sscanf (line, " q %n", &scan_len);
    if (scan_len == input_len) {
      free (line);
      goto quit;
    }

    char column;
    char row_digits[3];  /* 2 chars for MAX_BOARD_SIZE=10 and one for \0 */
    scan_len = 0;
    sscanf (line, " %c %2[0-9] %n", &column, row_digits, &scan_len);
    free (line);

    if (scan_len != input_len) {
      goto wrong_input;
    }

    column |= LOWERCASE;
    if (column < 'a' || column >= 'a' + (int) size) {
      fputs ("Column out of bounds. ", stdout);
      goto wrong_input;
    }

    size_t row;
    if (row_digits[0] == '0' && row_digits[1] != '\0') {
      fputs ("Malformed row. ", stdout);
      goto wrong_input;
    }

    row = strtol (row_digits, NULL, 10);
    if (row > size || row <= 0) {
      fputs ("Row out of bounds. ", stdout);
      goto wrong_input;
    }

    move_t move = { row - 1, column - 'a' };
    if (board_is_move_valid (board, move))
      return move;
    fputs ("This move is invalid. ", stdout);

    wrong_input:
    fputs ("Wrong input, try again!\n", stdout);
  }

  quit:
  fputs ("Quitting, do you want to save this game (y/N)? ", stdout);

  char* line = NULL;
  size_t line_size = 0;
  ssize_t input_len = getline (&line, &line_size, stdin);
  if (input_len == -1) {
    free (line);
    goto eof;
  }

  int scan_len = 0;
  char option;
  sscanf (line, " %c %n", &option, &scan_len);
  free (line);
  if (scan_len == input_len && (option | LOWERCASE) == 'y') {
    save_game (board);
  }

  eof:
  board_set_player (board, EMPTY_DISC);
  return (move_t) { size, size };
}


move_t random_player (board_t* board) {
  if (board == NULL)
    return (move_t) { MAX_BOARD_SIZE, MAX_BOARD_SIZE };

  size_t move_count = board_count_player_moves (board);
  if (move_count == 0) {
    board_set_player (board, EMPTY_DISC);
    size_t size = board_size (board);
    return (move_t) { size, size };
  }

  static bool seed_initialized = false;
  if (!seed_initialized) {
    srand (time (NULL) * getpid ());
    seed_initialized = true;
  }

  move_t move;
  int r = rand () % move_count;
  for (int i = 0; i <= r; i++)
    move = board_next_move (board);
  return move;
}

static int score_heuristic (board_t* board, disc_t player) {
  score_t score = board_score (board);

  if (board_player (board) == EMPTY_DISC) {
    if (score.white == score.black)
      return 0;

    if ((player == BLACK_DISC && score.black > score.white)
        || (player == WHITE_DISC && score.white > score.black))
        return INT_MAX;
    return INT_MIN;
  }

  if (player == WHITE_DISC)
    return score.white - score.black;
  return score.black - score.white;
}


static int max (board_t* board, disc_t player, unsigned int depth);

static int min (board_t* board, disc_t player, unsigned int depth) {
  if (depth == 0 || board_player (board) == EMPTY_DISC)
    return score_heuristic (board, player);
  depth--;

  size_t move_count = board_count_player_moves (board);
  int worst_move_heu = INT_MAX;
  for (size_t i = 0; i < move_count; i++) {
    move_t move = board_next_move (board);

    board_t* next_board = board_copy (board);
    if (next_board == NULL)
      break;
    board_play (next_board, move);

    disc_t next_player = board_player (next_board);
    int heu;
    if (next_player == player)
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
  if (depth == 0 || board_player (board) == EMPTY_DISC)
    return score_heuristic (board, player);
  depth--;

  size_t move_count = board_count_player_moves (board);
  int best_move_heu = INT_MIN;
  for (size_t i = 0; i < move_count; i++) {
    move_t move = board_next_move (board);

    board_t* next_board = board_copy (board);
    if (next_board == NULL)
      break;
    board_play (next_board, move);

    disc_t next_player = board_player (next_board);
    int heu;
    if (next_player == player)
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
  if (board == NULL)
    return (move_t) { MAX_BOARD_SIZE, MAX_BOARD_SIZE };

  size_t move_count = board_count_player_moves (board);
  if (move_count == 0) {
    board_set_player (board, EMPTY_DISC);
    size_t size = board_size (board);
    return (move_t) { size, size };
  }

  disc_t player = board_player (board);

  move_t best_move;
  int best_move_heu = INT_MIN;
  for (size_t i = 0; i < move_count; i++) {
    move_t move = board_next_move (board);

    board_t* next_board = board_copy (board);
    if (next_board == NULL)
      break;
    board_play (next_board, move);

    disc_t next_player = board_player (next_board);
    int heu;
    if (next_player == player)
      heu = max (next_board, player, 4);
    else
      heu = min (next_board, player, 4);

    if (heu > best_move_heu) {
      best_move = move;
      best_move_heu = heu;
    }

    board_free (next_board);
  }

  if (best_move_heu == INT_MIN)
    return random_player (board);

  return best_move;
}


static int max_ab (board_t* board, disc_t player, unsigned int depth, int alpha, int beta, int end_time);

static int min_ab (board_t* board, disc_t player, unsigned int depth, int alpha, int beta, int end_time) {
  if (depth == 0 || board_player (board) == EMPTY_DISC || time(NULL) >= end_time -1)
    return score_heuristic (board, player);
  depth--;

  size_t move_count = board_count_player_moves (board);
  int worst_move_heu = INT_MAX;
  for (size_t i = 0; i < move_count; i++) {
    move_t move = board_next_move (board);

    board_t* next_board = board_copy (board);
    if (next_board == NULL)
      break;
    board_play (next_board, move);

    disc_t next_player = board_player (next_board);
    int heu;
    if (next_player == player)
      heu = max_ab (next_board, player, depth, alpha, beta, end_time);
    else
      heu = min_ab (next_board, player, depth, alpha, beta, end_time);

    if (heu < worst_move_heu) {
      worst_move_heu = heu;
      if (worst_move_heu < beta)
        beta = worst_move_heu;

      if (alpha >= beta) {
        board_free (next_board);
        break;
      }
    }

    board_free (next_board);
  }

  return worst_move_heu;
}


static int max_ab (board_t* board, disc_t player, unsigned int depth, int alpha, int beta, int end_time) {
  if (depth == 0 || board_player (board) == EMPTY_DISC || time(NULL) >= end_time -1)
    return score_heuristic (board, player);
  depth--;

  size_t move_count = board_count_player_moves (board);
  int best_move_heu = INT_MIN;
  for (size_t i = 0; i < move_count; i++) {
    move_t move = board_next_move (board);

    board_t* next_board = board_copy (board);
    if (next_board == NULL)
      break;
    board_play (next_board, move);

    disc_t next_player = board_player (next_board);
    int heu;
    if (next_player == player)
      heu = max_ab (next_board, player, depth, alpha, beta, end_time);
    else
      heu = min_ab (next_board, player, depth, alpha, beta, end_time);

    if (heu > best_move_heu) {
      best_move_heu = heu;
      if (best_move_heu > alpha)
        alpha = best_move_heu;

      if (alpha >= beta) {
        board_free (next_board);
        break;
      }
    }

    board_free (next_board);
  }

  return best_move_heu;
}


move_t minimax_ab_player (board_t* board) {
  if (board == NULL)
    return (move_t) { MAX_BOARD_SIZE, MAX_BOARD_SIZE };

  size_t move_count = board_count_player_moves (board);
  if (move_count == 0) {
    board_set_player (board, EMPTY_DISC);
    size_t size = board_size (board);
    return (move_t) { size, size };
  }

  time_t end_time = time(NULL) + player_timeout;
  disc_t player = board_player (board);
  int alpha = INT_MIN;
  int beta = INT_MAX;

  move_t best_move;
  int best_move_heu = INT_MIN;
  for (size_t i = 0; i < move_count; i++) {
    move_t move = board_next_move (board);

    board_t* next_board = board_copy (board);
    if (next_board == NULL)
      break;
    board_play (next_board, move);

    disc_t next_player = board_player (next_board);
    int heu;
    if (next_player == player)
      heu = max_ab (next_board, player, 4, alpha, beta, end_time);
    else
      heu = min_ab (next_board, player, 4, alpha, beta, end_time);

    if (heu > best_move_heu) {
      best_move = move;
      best_move_heu = heu;
      if (best_move_heu > alpha)
        alpha = best_move_heu;

      if (alpha >= beta) {
        board_free (next_board);
        break;
      }
    }

    board_free (next_board);
  }

  if (best_move_heu == INT_MIN)
    return random_player (board);

  return best_move;
}


tactic_t tactic_human = { "human", human_player };
tactic_t tactic_random = { "random", random_player };
tactic_t tactic_minimax = { "minimax", minimax_player };
tactic_t tactic_minimax_ab = { "minimax alpha/beta", minimax_ab_player };
