#include "player.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <ctype.h>
#include <err.h>
#include <limits.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>


#define DEFAULT_NAME "board.txt"
#define LOWERCASE 0x20
#define INITIAL_DEPTH 4
#define NOISE_FACTOR 16
#define TIME_MARGIN 5


int player_timeout = DEFAULT_TIMEOUT;


/* Like time (NULL), but returns the time in milliseconds instead of seconds. */
static unsigned int millisec_time () {
  struct timeval tv;
  gettimeofday (&tv, NULL);
  return tv.tv_sec * 1000 + tv.tv_usec / 1000;
}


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
      /* Remove potential trailing newline */
      if (filename[input_len - 1] == '\n')
        filename[input_len - 1] = '\0';
      fd = fopen (filename + spaces, "w");
    }
  }
  free (filename);

  if (fd == NULL)
    errx (EXIT_FAILURE, "couldn't open file");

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
  fclose (fd);
  errx (EXIT_FAILURE, "error writing to file");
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
    sscanf (line, " %*[qQ] %n", &scan_len);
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


void initialize_seed () {
  static bool seed_initialized = false;
  if (seed_initialized)
    return;

  int seed = (time (NULL) * getpid ());
  srand (seed);
  seed_initialized = true;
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

  move_t move;
  int r = rand () % move_count;
  for (int i = 0; i <= r; i++)
    move = board_next_move (board);
  return move;
}


/* Functions min and max differ very slightly, in essence they do the same
 * thing. It is therefore better to just have one function that does min or max
 * depending on the current simulated player, depending on whether it
 * corresponds to the algorithm's player or its opponent.
 * This avoids the risk of making tweaks on one function but forgetting to make
 * them in the other.*/
static int optimizer (board_t* board, const disc_t player,
                      unsigned int depth, move_t* ret_move,
                      const unsigned int end_time,
                      int (*heuristic) (board_t*, disc_t)) {
  if (depth == 0
      || board_player (board) == EMPTY_DISC
      || millisec_time () >= end_time - TIME_MARGIN) {
    if (ret_move != NULL)
      *ret_move = random_player (board);

    return heuristic (board, player);
  }

  depth--;
  bool maximize = board_player (board) == player;

  size_t move_count = board_count_player_moves (board);
  move_t optimal_move;
  int optimal_move_heu = maximize ? INT_MIN : INT_MAX;
  for (size_t i = 0; i < move_count; i++) {
    move_t move = board_next_move (board);

    board_t* next_board = board_copy (board);
    if (next_board == NULL)
      break;
    board_play (next_board, move);

    int heu = optimizer (next_board, player, depth, NULL, end_time, heuristic);

    board_free (next_board);

    /* Apply noise if at root of tree, checking for oveflow. */
    if (ret_move != NULL
        && heu < INT_MAX / NOISE_FACTOR
        && heu > INT_MIN / NOISE_FACTOR) {
      heu = heu * NOISE_FACTOR + rand () % NOISE_FACTOR;
    }

    if (heu == optimal_move_heu)
      continue;

    if (maximize)
      optimal_move_heu = heu > optimal_move_heu ? heu : optimal_move_heu;
    else
      optimal_move_heu = heu < optimal_move_heu ? heu : optimal_move_heu;

    /* If we updated optimal_move_heu, update optimal_move. */
    if (heu == optimal_move_heu)
      optimal_move = move;
  }

  if (ret_move != NULL)
    *ret_move = optimal_move;

  return optimal_move_heu;
}


static int optimizer_ab (board_t* board, const disc_t player,
                         unsigned int depth, move_t* ret_move, int alpha,
                         int beta, const unsigned int end_time,
                         int (*heuristic) (board_t*, disc_t)) {
  if (depth == 0
      || board_player (board) == EMPTY_DISC
      || millisec_time () >= end_time - TIME_MARGIN) {
    if (ret_move != NULL)
      *ret_move = random_player (board);

    return heuristic (board, player);
  }

  depth--;
  bool maximize = board_player (board) == player;

  size_t move_count = board_count_player_moves (board);
  move_t optimal_move;
  int optimal_move_heu = maximize ? INT_MIN : INT_MAX;
  for (size_t i = 0; i < move_count; i++) {
    move_t move = board_next_move (board);

    board_t* next_board = board_copy (board);
    if (next_board == NULL)
      break;
    board_play (next_board, move);

    int heu;
    if (ret_move != NULL) {
      /* Alpha and beta need to be rescaled deeper in the tree. */
      heu = optimizer_ab (next_board, player, depth, NULL,
                          alpha/NOISE_FACTOR, beta/NOISE_FACTOR, end_time, heuristic);
      /* Apply noise if at root of tree, checking for oveflow. */
      if (heu < INT_MAX / NOISE_FACTOR && heu > INT_MIN / NOISE_FACTOR)
        heu = heu * NOISE_FACTOR + rand () % NOISE_FACTOR;
    } else {
      heu = optimizer_ab (next_board, player, depth, NULL,
                          alpha, beta, end_time, heuristic);
    }


    board_free (next_board);


    if (heu == optimal_move_heu)
      continue;

    if (maximize) {
      optimal_move_heu = heu > optimal_move_heu ? heu : optimal_move_heu;
      alpha = optimal_move_heu > alpha ? optimal_move_heu : alpha;
    } else {
      optimal_move_heu = heu < optimal_move_heu ? heu : optimal_move_heu;
      beta = optimal_move_heu < beta ? optimal_move_heu : beta;
    }

    /* If we updated optimal_move_heu, update optimal_move. */
    if (heu == optimal_move_heu)
      optimal_move = move;

    if (alpha >= beta)
      break;
  }

  if (ret_move != NULL)
    *ret_move = optimal_move;

  return optimal_move_heu;
}


/* These functions allow us to use the minimax algorithm and its alpha/beta and
 * iterative deepening variatons on any heuristic without a hastle. */
static move_t general_minimax (board_t* board, unsigned int depth,
                               int (*heuristic) (board_t*, disc_t)) {
  if (board == NULL)
    return (move_t) { MAX_BOARD_SIZE, MAX_BOARD_SIZE };

  size_t move_count = board_count_player_moves (board);
  if (move_count == 0) {
    board_set_player (board, EMPTY_DISC);
    size_t size = board_size (board);
    return (move_t) { size, size };
  }

  if (move_count == 1)
    return board_next_move (board);

  unsigned int end_time = millisec_time () + player_timeout * 1000;
  disc_t player = board_player (board);

  move_t best_move;
  int best_move_heu = optimizer (board, player, depth, &best_move,
                                 end_time, heuristic);

  /* If best_move was never set, best_move_heu is INT_MIN and losing is
   * inevitable. */
  if (best_move_heu == INT_MIN)
    return random_player (board);

  return best_move;
}


static move_t general_alpha_beta (board_t* board, unsigned int depth,
                                  int (*heuristic) (board_t*, disc_t)) {
  if (board == NULL)
    return (move_t) { MAX_BOARD_SIZE, MAX_BOARD_SIZE };

  size_t move_count = board_count_player_moves (board);
  if (move_count == 0) {
    board_set_player (board, EMPTY_DISC);
    size_t size = board_size (board);
    return (move_t) { size, size };
  }

  if (move_count == 1)
    return board_next_move (board);

  unsigned int end_time = millisec_time () + player_timeout * 1000;
  disc_t player = board_player (board);

  move_t best_move;
  int best_move_heu = optimizer_ab (board, player, depth, &best_move,
                                    INT_MIN, INT_MAX, end_time, heuristic);

  if (best_move_heu == INT_MIN)
    return random_player (board);

  return best_move;
}


/* Iterative deepening is method of using the minimax algorithm without fixing
 * the maximum depth in advance. It applies the minimax algorithm with
 * progressively greater depths until its time runs out. */
static move_t general_iterative_deepening (board_t* board,
                                           int (*heuristic) (board_t*, disc_t)
                                           ) {
  if (board == NULL)
    return (move_t) { MAX_BOARD_SIZE, MAX_BOARD_SIZE };

  size_t move_count = board_count_player_moves (board);
  if (move_count == 0) {
    board_set_player (board, EMPTY_DISC);
    size_t size = board_size (board);
    return (move_t) { size, size };
  }

  if (move_count == 1)
    return board_next_move (board);

  unsigned int end_time = millisec_time () + player_timeout * 1000;
  disc_t player = board_player (board);

  move_t new_best_move = board_next_move (board);
  int new_best_move_heu = INT_MIN;
  move_t best_move = new_best_move;
  int best_move_heu = new_best_move_heu;

  int depth = 1;
  while (millisec_time () < end_time - TIME_MARGIN) {
    best_move = new_best_move;
    best_move_heu = new_best_move_heu;
    if (best_move_heu == INT_MAX)
      break;

    new_best_move_heu = optimizer_ab (board, player, depth, &new_best_move,
                                      INT_MIN, INT_MAX, end_time, heuristic);
    depth++;
  }

  /* If best_move was never set, best_move_heu is INT_MIN and losing is
   * inevitable. */
  if (best_move_heu == INT_MIN)
    return random_player (board);

  return best_move;
}


static int score_heuristic (board_t* board, disc_t player) {
  score_t score = board_score (board);

  int rel_score = player == BLACK_DISC
                ? score.black - score.white
                : score.white - score.black;

  /* If the game is over, the score is of maximum importance. */
  if (board_player (board) == EMPTY_DISC) {
    if (rel_score == 0)
      return 0;
    return rel_score > 0 ? INT_MAX : INT_MIN;
  }

  return rel_score;
}

/* With a the heuristic we just defined, we create 3 tactic functions. */
move_t minimax_player (board_t* board) {
  return general_minimax (board, INITIAL_DEPTH, score_heuristic);
}

move_t alpha_beta_player (board_t* board) {
  return general_alpha_beta (board, INITIAL_DEPTH, score_heuristic);
}

move_t iterative_deepening_player (board_t* board) {
  return general_iterative_deepening (board, score_heuristic);
}


/* This heuristic reflects the advantage the given player has in terms of
 * stable discs.
 * It still first checks for game win/loss like score_heuristic. */
static int stability_heuristic (board_t* board, disc_t player) {
  score_t score = board_score (board);

  int rel_score = player == BLACK_DISC
                ? score.black - score.white
                : score.white - score.black;

  /* If the game is over, the score is of maximum importance. */
  if (board_player (board) == EMPTY_DISC) {
    if (rel_score == 0)
      return 0;
    return rel_score > 0 ? INT_MAX : INT_MIN;
  }

  return board_stable (board, player);
}

move_t stability_deepening_player (board_t* board) {
  return general_iterative_deepening (board, stability_heuristic);
}


static int hybrid_heuristic (board_t* board, disc_t player) {
  score_t score = board_score (board);

  int rel_score = player == BLACK_DISC
                ? score.black - score.white
                : score.white - score.black;

  /* If the game is over, the score is of maximum importance. */
  if (board_player (board) == EMPTY_DISC) {
    if (rel_score == 0)
      return 0;
    return rel_score > 0 ? INT_MAX : INT_MIN;
  }

  return (
      - 32 * board_frontiers (board, player)
      + 32 * board_stable (board, player)
      + 1 * board_mobility (board, player)
      - 20 * board_unstable (board, player)
      );
}

move_t hybrid_player (board_t* board) {
  return general_iterative_deepening (board, hybrid_heuristic);
}
