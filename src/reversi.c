#include "board.h"
#include "reversi.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <err.h>
#include <getopt.h>


static bool contest_mode = false;
static bool verbose = false;

/* Allocating this string for every function that uses it is redundant and
 * clunky. If, later on, functions were to produce errors without exiting the
 * program, this would still not be an issue, since an error message is stored,
 * printed, and never used again by a function, so this variable may be freely
 * rewritten afterwards by other functions. */
static char errmsg[MAX_ERR_SIZE];


static char discard_comment (FILE* fd) {
  char ch;
  do {
    ch = fgetc (fd);
  } while (ch != '\n' && ch != EOF);
  return ch;
}


static char read_character (FILE* fd) {
  char ch;
  while (true) {
    ch = fgetc (fd);
    switch (ch) {
      case '#':
        return discard_comment (fd);
      case ' ':
      case '\t':
        break;
      default:
        return ch;
    }
  }
}


static disc_t read_player (FILE* fd) {
  char ch;
  do { /* Ignore all empty lines */
    ch = read_character (fd);
  } while (ch == '\n');
  if (ch ==  EOF) {
    snprintf (errmsg, MAX_ERR_SIZE, "player is missing");
    goto encountered_error;
  }

  if (ch != BLACK_DISC && ch != WHITE_DISC) {
    snprintf (errmsg, MAX_ERR_SIZE, "player is incorrect");
    goto encountered_error;
  }
  return ch;

  encountered_error:
  fclose (fd);
  fprintf (stderr, "error: %s\n", errmsg);
  exit (EXIT_FAILURE);
}


static board_t* read_first_row (FILE* fd, const disc_t player) {
  char ch;
  do { /* Ignore all empty lines */
    ch = read_character (fd);
  } while (ch == '\n');
  if (ch == EOF) {
    snprintf (errmsg, MAX_ERR_SIZE, "board is missing");
    goto encountered_error;
  }

  disc_t first_row[MAX_BOARD_SIZE];
  size_t size;
  for (size = 0; size < MAX_BOARD_SIZE; size++) {
    switch (ch) {
      case BLACK_DISC:
      case WHITE_DISC:
      case EMPTY_DISC:
        first_row[size] = ch;
        break;
      case '\n':
        goto line_end;
      default:
        snprintf (errmsg, MAX_ERR_SIZE, "wrong character");
        goto encountered_error;
    }
    ch = read_character (fd);
    if (ch == EOF) {
      snprintf (errmsg, MAX_ERR_SIZE, "board only has 1 row");
      goto encountered_error;
    }
  }
  if (ch != '\n') {
    snprintf (errmsg, MAX_ERR_SIZE, "1st row has too many columns");
    goto encountered_error;
  }
  line_end:
  if (size % 2 != 0 || size < MIN_BOARD_SIZE || size > MAX_BOARD_SIZE) {
    snprintf (errmsg, MAX_ERR_SIZE, "invalid number of columns");
    goto encountered_error;
  }

  board_t* board = board_alloc (size, player);
  if (board == NULL) return NULL;
  for (size_t column = 0; column < size; column++)
    board_set (board, first_row[column], 0, column);

  return board;

  encountered_error:
  fclose (fd);
  fprintf (stderr, "error: %s\n", errmsg);
  exit (EXIT_FAILURE);
}


static void read_row (FILE* fd, board_t* board, const size_t row) {
  char ch;
  do { /* Ignore all empty lines */
    ch = read_character (fd);
  } while (ch == '\n');

  for (size_t column = 0; column < board_size (board); column++) {
    switch (ch) {
      case EOF:
        snprintf (errmsg, MAX_ERR_SIZE, "not enough rows");
        goto encountered_error;
      case '\n':
        if (column != 0) {
          snprintf (errmsg, MAX_ERR_SIZE, "row is too short");
          goto encountered_error;
        }
        break;
      case BLACK_DISC:
      case WHITE_DISC:
      case EMPTY_DISC:
        board_set (board, ch, row, column);
        break;
      default:
        snprintf (errmsg, MAX_ERR_SIZE, "invalid char");
        goto encountered_error;
    }
    ch = read_character (fd);
  }
  if ( ch != '\n' && ch != EOF) {
    snprintf (errmsg, MAX_ERR_SIZE, "row is too long");
    goto encountered_error;
  }
  return;

  encountered_error:
  board_free (board);
  fclose (fd);
  fprintf (stderr, "error: %s\n", errmsg);
  exit (EXIT_FAILURE);
}


static board_t* file_parser (const char* filename) {
  FILE* fd  = fopen (filename, "r");
  board_t* board = NULL;

  if (fd == NULL) {
    snprintf (errmsg, MAX_ERR_SIZE, "could not open file");
    goto encountered_error_no_board;
  }

  disc_t player = read_player (fd);
  board = read_first_row (fd, player);
  if (board == NULL) {
    snprintf (errmsg, MAX_ERR_SIZE, "out of memory");
    goto encountered_error;
  }
  size_t size = board_size (board);

  for (size_t row = 1; row < size; row++)
    read_row (fd, board, row);

  char ch;
  do { /* Ignore all empty lines */
    ch = read_character (fd);
  } while (ch == '\n');
  if (ch != EOF) {
    snprintf (errmsg, MAX_ERR_SIZE, "too many lines");
    goto encountered_error;
  }

  fclose (fd);
  return board;

  encountered_error:
  board_free (board);
  encountered_error_no_board:
  fclose (fd);
  fprintf (stderr, "error: %s\n", errmsg);
  exit (EXIT_FAILURE);
}


static void usage (void) {
  fputs ("Try `reversi --help' for more information.\n", stdout);
  exit (EXIT_SUCCESS);
}


int main (int argc, char* argv[]) {
  int optc;
  const char* opts = "s:b:w:cvVh";

  const struct option long_opts[] = {
    { "size",     required_argument, NULL, 's' },
    { "black-ai", required_argument, NULL, 'b' },
    { "white-ai", required_argument, NULL, 'w' },
    { "contest",  no_argument,       NULL, 'c' },
    { "verbose",  no_argument,       NULL, 'v' },
    { "version",  no_argument,       NULL, 'V' },
    { "help",     no_argument,       NULL, 'h' },
    { NULL,       0,                 NULL,  0  }
  };

  size_t board_size = DEFAULT_BOARD_SIZE;
  int black_tactic = 0;
  int white_tactic = 0;


  while ((optc = getopt_long (argc, argv, opts, long_opts, NULL)) != -1) {
    switch (optc) {
      case 's': /* size */
        board_size = atoi (optarg) * 2;
        if (board_size < MIN_BOARD_SIZE || board_size > MAX_BOARD_SIZE)
          usage ();
        break;
      case 'b': /* black AI */
        black_tactic = atoi (optarg);
        /* This if statement will likely become more expressive in a future
         * homework, with no "magic numbers" 0 and 2 */
        if (black_tactic < 0 || black_tactic > 2)
          usage ();
        break;
      case 'w': /* white AI */
        white_tactic = atoi (optarg);
        /* This if statement will likely become more expressive in a future
         * homework, with no "magic numbers" 0 and 2 */
        if (white_tactic < 0 || white_tactic > 2)
          usage ();
        break;
      case 'c': /* contest */
        contest_mode = true;
        break;
      case 'v': /* verbose */
        verbose = true;
        break;
      case 'V': /* version */
        printf ("reversi %d.%d.%d\n"
                "This software allows to play the reversi game.\n",
                VERSION, SUBVERSION, REVISION);
        exit (EXIT_SUCCESS);
      case 'h': /* help */
        fputs (
          "Usage: reversi ([-s SIZE|-b[N]|-w[N]|-c|-v|-V|-h] [FILE])\n"
          "Play a reversi game with human or program players.\n"
          "  -s, --size SIZE        board size (min=1, max=5 (default=4))\n"
          "  -b[N], --black-ai[=N]  set tactic of black player (default: 0)\n"
          "  -w[N], --white-ai[=N]  set tactic of white player (default: 0)\n"
          "  -c, --contest          enable 'contest' mode\n"
          "  -v, --verbose          verbose output\n"
          "  -V, --version          display version and exit\n"
          "  -h, --help             display this help and exit\n"
          "\n"
          "Tactics list: human (0), random (1), minimax (2)\n",
          stdout);
        exit (EXIT_SUCCESS);
      default:
        usage ();
    }
  }

  board_t* board;
  if (optind < argc) {
    char* pathname = argv[optind];
    if (access (pathname, R_OK)) {
      err (EXIT_FAILURE, "%s", pathname);
    }
    board = file_parser (pathname);
  } else {
    board = board_init (board_size);
  }
  if (board == NULL) err (EXIT_FAILURE, "our of memory");
  board_print (board, stdout);
  board_free (board);

  return EXIT_SUCCESS;
}
