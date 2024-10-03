#include "board.h"
#include "reversi.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <err.h>
#include <getopt.h>


#define UNUSED __attribute__((unused))


static bool verbose = false;


_Noreturn static void parser_error (FILE* fd, board_t* board, char* errmsg) {
  board_free (board);
  fclose (fd);
  fprintf (stderr, "error: %s\n", errmsg);
  exit (EXIT_FAILURE);
}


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


UNUSED static disc_t read_player (FILE* fd) {
  char ch;
  do { /* Ignore all empty lines */
    ch = read_character (fd);
  } while (ch == '\n');
  if (ch ==  EOF) {
    parser_error (fd, NULL, "player is missing");
  }

  if (ch != BLACK_DISC && ch != WHITE_DISC) {
    char errmsg[MAX_ERR_SIZE];
    snprintf (errmsg, MAX_ERR_SIZE, "invalid player character '%c'", ch);
    parser_error (fd, NULL, errmsg);
  }
  return ch;
}


UNUSED static board_t* read_first_row (FILE* fd, const disc_t player) {
  char ch;
  do { /* Ignore all empty lines */
    ch = read_character (fd);
  } while (ch == '\n');
  if (ch == EOF) {
    parser_error (fd, NULL, "board is missing");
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
        char errmsg[MAX_ERR_SIZE];
        snprintf (errmsg, MAX_ERR_SIZE, "invalid character '%c' in row 0", ch);
        parser_error (fd, NULL, errmsg);
    }
    ch = read_character (fd);
    if (ch == EOF) {
      parser_error (fd, NULL, "board has only 1 row");
    }
  }
  if (ch != '\n') {
    parser_error (fd, NULL, "row 1 is too long");
  }
  line_end:
  if (size < MIN_BOARD_SIZE) {
    parser_error (fd, NULL, "row 1 is too short");
  }
  if (size % 2 != 0) {
    char errmsg[MAX_ERR_SIZE];
    snprintf (errmsg, MAX_ERR_SIZE, "%ld is not a valid number of columns", size);
    parser_error (fd, NULL, errmsg);
  }

  board_t* board = board_alloc (size, player);
  if (board == NULL) return NULL;
  for (size_t column = 0; column < size; column++)
    board_set (board, first_row[column], 0, column);

  return board;
}


UNUSED static void read_row (FILE* fd, board_t* board, const size_t row) {
  char ch;
  do { /* Ignore all empty lines */
    ch = read_character (fd);
  } while (ch == '\n');

  char errmsg[MAX_ERR_SIZE];
  for (size_t column = 0; column < board_size (board); column++) {
    switch (ch) {
      case EOF:
        if (column == 0) {
          snprintf (errmsg, MAX_ERR_SIZE, "board is missing %ld row(s)", board_size (board) - row);
          parser_error (fd, board, errmsg);
        }
        /* FALLTHROUGH */

      case '\n':
        snprintf (errmsg, MAX_ERR_SIZE, "row %ld is too short", row);
        parser_error (fd, board, errmsg);

      case BLACK_DISC:
      case WHITE_DISC:
      case EMPTY_DISC:
        board_set (board, ch, row, column);
        break;

      default:
        snprintf (errmsg, MAX_ERR_SIZE, "invalid character '%c' in row %ld", ch, row);
        parser_error (fd, board, errmsg);
    }
    ch = read_character (fd);
  }
  if ( ch != '\n' && ch != EOF) {
    snprintf (errmsg, MAX_ERR_SIZE, "row %ld is too long", row);
    parser_error (fd, board, errmsg);
  }
}


static board_t* file_parser (const char* filename) {
  FILE* fd  = fopen (filename, "r");

  if (fd == NULL)
    parser_error (fd, NULL, "could not open file");

  /* Read player */
  disc_t player = EMPTY_DISC;
  bool comment = false;
  char ch;
  do {
    ch = getc (fd);
    if (comment == true) {
      if (!(ch == '\n' || ch == EOF))
        continue;
      comment = false;
    }
    switch (ch) {
      case EOF:
        parser_error (fd, NULL, "player is missing");

      case '#':
        comment = true;
        break;

      case ' ':
      case '\t':
      case '\n':
        continue;
        break;

      case BLACK_DISC:
      case WHITE_DISC:
        player = ch;
        break;

      default:
        char errmsg[MAX_ERR_SIZE];
        snprintf (errmsg, MAX_ERR_SIZE, "invalid player character '%c'", ch);
        parser_error (fd, NULL, errmsg);
    }
  } while (ch != EOF && player == EMPTY_DISC);

  /* Read first row to determine size */
  char errmsg[MAX_ERR_SIZE];
  size_t row = 0;
  size_t column = 0;
  disc_t grid[MAX_BOARD_SIZE][MAX_BOARD_SIZE];
  do {
    ch = getc (fd);
    if (comment == true) {
      if (!(ch == '\n' || ch == EOF))
        continue;
      comment = false;
    }
    switch (ch) {
      case EOF:
        if (column == 0) {
          parser_error (fd, NULL, "board is missing");
        }
        parser_error (fd, NULL, "board has only 1 row");

      case '#':
        comment = true;
        break;

      case ' ':
      case '\t':
        continue;
        break;

      case '\n':
        if (column == 0)
          continue;
        if (column < MIN_BOARD_SIZE) {
          snprintf (errmsg, MAX_ERR_SIZE, "row %ld is too short", row);
          parser_error (fd, NULL, errmsg);
        }
        if (column % 2 != 0) {
          snprintf (errmsg, MAX_ERR_SIZE, "%ld is not a valid number of columns", column);
          parser_error (fd, NULL, errmsg);
        }
        break;

      case BLACK_DISC:
      case WHITE_DISC:
      case EMPTY_DISC:
        if (column == MAX_BOARD_SIZE) {
          snprintf (errmsg, MAX_ERR_SIZE, "row %ld is too long", row);
          parser_error (fd, NULL, errmsg);
        }
        grid[row][column] = ch;
        column++;
        break;

      default:
        snprintf (errmsg, MAX_ERR_SIZE, "invalid character '%c' in row 0", ch);
        parser_error (fd, NULL, errmsg);
    }
  } while (ch != EOF &&  !(ch == '\n' && column > 0));

  size_t size = column;

  /* Read rest of board */
  column = 0;
  row++;
  do {
    ch = getc (fd);
    if (comment == true) {
      if (!(ch == '\n' || ch == EOF))
        continue;
      comment = false;
    }
    switch (ch) {
      case '#':
        comment = true;
        break;

      case ' ':
      case '\t':
        continue;
        break;

      case EOF:
        if (column == size) {
          column = 0;
          row++;
        }
        if (row < size) {
          if (column < size) {
            snprintf (errmsg, MAX_ERR_SIZE, "row %ld is too short", row);
            parser_error (fd, NULL, errmsg);
          }
          parser_error (fd, NULL, "board has too few rows");
        }
        break;

      case '\n':
        if (column == 0)
          continue;
        if (column < size) {
          snprintf (errmsg, MAX_ERR_SIZE, "row %ld is too short", row);
          parser_error (fd, NULL, errmsg);
        }
        column = 0;
        row++;
        break;

      case BLACK_DISC:
      case WHITE_DISC:
      case EMPTY_DISC:
        if (column == size) {
          snprintf (errmsg, MAX_ERR_SIZE, "row %ld is too long", row);
          parser_error (fd, NULL, errmsg);
        }
        if (row == size) {
          snprintf (errmsg, MAX_ERR_SIZE, "board has too many rows");
          parser_error (fd, NULL, errmsg);
        }
        grid[row][column] = ch;
        column++;
        break;

      default:
        snprintf (errmsg, MAX_ERR_SIZE, "invalid character '%c' in row %ld", ch, row);
        parser_error (fd, NULL, errmsg);
    }
  } while (ch != EOF);

  board_t* board = board_alloc (size, player);
  if (board == NULL) goto close_file;
  for (size_t row = 0; row < size; row++)
    for (size_t column = 0; column < size; column++)
      board_set (board, grid[row][column], row, column);

  return board;

  close_file:
  fclose (fd);
  return NULL;
}


static void invalid_argument (char* argument, char* option) {
  fprintf (stderr, "invalid argument '%s' for option '%s'", argument, option);
  exit (EXIT_FAILURE);
}


int main (int argc, char* argv[]) {
  int optc;
  const char* opts = "s:b::w::cvVh";

  const struct option long_opts[] = {
    { "size",     required_argument, NULL, 's' },
    { "black-ai", optional_argument, NULL, 'b' },
    { "white-ai", optional_argument, NULL, 'w' },
    { "contest",  no_argument,       NULL, 'c' },
    { "verbose",  no_argument,       NULL, 'v' },
    { "version",  no_argument,       NULL, 'V' },
    { "help",     no_argument,       NULL, 'h' },
    { NULL,       0,                 NULL,  0  }
  };

  size_t board_size = DEFAULT_BOARD_SIZE;
  int black_tactic = 0;
  int white_tactic = 0;
  /* UNUSED to avoid unnecessary compiler warnings, for now */
  UNUSED bool contest_mode = false;

  while ((optc = getopt_long (argc, argv, opts, long_opts, NULL)) != -1) {
    switch (optc) {
      case 's': /* size */
        board_size = atoi (optarg) * 2;
        if (board_size < MIN_BOARD_SIZE || board_size > MAX_BOARD_SIZE)
          invalid_argument (optarg, "size");
        break;

      case 'b': /* black AI */
        if (optarg == 0) break;
        black_tactic = atoi (optarg);
        /* This if statement will likely become more expressive in a future
         * homework, with no "magic numbers" 0 and 2 */
        if (black_tactic < 0 || black_tactic > 2)
          invalid_argument (optarg, "black-ai");
        break;

      case 'w': /* white AI */
        if (optarg == 0) break;
        white_tactic = atoi (optarg);
        /* This if statement will likely become more expressive in a future
         * homework, with no "magic numbers" 0 and 2 */
        if (white_tactic < 0 || white_tactic > 2)
          invalid_argument (optarg, "white-ai");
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
        return EXIT_SUCCESS;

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
        return EXIT_SUCCESS;

      default:
        fputs ("Try `reversi --help' for more information.\n", stderr);
        return EXIT_FAILURE;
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
  if (board == NULL) err (EXIT_FAILURE, "out of memory");
  board_print (board, stdout);
  board_free (board);

  return EXIT_SUCCESS;
}
