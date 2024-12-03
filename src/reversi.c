#include "reversi.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <err.h>
#include <getopt.h>

#include "board.h"
#include "player.h"


#define DEFAULT_BOARD_SIZE 8
#define NUMBER_OF_TACTICS 6
#define DEFAULT_TACTIC 0
#define CONTEST_TACTIC 3


/* A tactic is more than just a way to choose a move: we also associate names
 * to tactics. Using structs to reflect this relationship prevents long
 * if-ifelse-elses on functions pointers. No, we cannot use switch staments on
 * pointers. */
typedef struct {
  char* name;
  move_t (*func) (board_t*);
} tactic_t;

tactic_t tactic_human = { "human", human_player };
tactic_t tactic_random = { "random", random_player };
tactic_t tactic_minimax = { "minimax", minimax_player };
tactic_t tactic_minimax_ab = { "minimax alpha/beta", alpha_beta_player };
tactic_t tactic_iterative_deepening = { "iterative deepening",
                                        iterative_deepening_player };
tactic_t tactic_stability_deepening = { "deep stable",
                                        stability_deepening_player };
tactic_t tactic_hybrid = { "hybrid", hybrid_player };


static bool verbose = false;


static int game (tactic_t black, tactic_t white, board_t* board) {
  char* first_player;
  if (board_player(board) == BLACK_DISC)
      first_player = "Black";
  else
      first_player = "White";

  printf (
    "Welcome to this reversi game!\n"
    "Black player (%c) is %s and white player (%c) is %s.\n"
    "%s player starts!\n",
    BLACK_DISC, black.name,
    WHITE_DISC, white.name, first_player);

  bool resigned = false;

  if (board_count_player_moves (board) == 0) {
    switch (board_player (board)) {
      case BLACK_DISC:
        board_set_player (board, WHITE_DISC);
        break;

      case WHITE_DISC:
        board_set_player (board, BLACK_DISC);
        break;

      default:
        goto game_end;
    }
    if (board_count_player_moves (board) == 0)
      goto game_end;
  }

  disc_t player;
  disc_t last_player;
  while ((player = board_player (board)) != EMPTY_DISC) {
    move_t move;
    if (player == BLACK_DISC)
      move = (*black.func) (board);
    else
      move = (*white.func) (board);

    resigned = !board_play (board, move);
    last_player = player;
  }

  game_end:

  int outcome;
  if (resigned) {
    if (last_player == BLACK_DISC) {
      printf ("Player '%c' resigned. Player '%c' wins the game.\n",
          BLACK_DISC, WHITE_DISC);
      outcome = -1;
    } else {
      printf ("Player '%c' resigned. Player '%c' wins the game.\n",
          WHITE_DISC, BLACK_DISC);
      outcome = -2;
    }
  } else {
    score_t score = board_score (board);
    if (score.black > score.white) {
      printf ("Player '%c' wins the game.\n", BLACK_DISC);
      outcome = 1;
    } else if (score.white > score.black) {
      printf ("Player '%c' wins the game.\n", WHITE_DISC);
      outcome = 2;
    } else {
      puts ("Draw game, no winner.");
      outcome = 0;
    }
  }

  board_print (board, stdout);
  puts ("Thanks for playing, see you soon!");
  return outcome;
}


static board_t* file_parser (const char* filename) {
  FILE* fd  = fopen (filename, "r");
  if (fd == NULL)
    errx (EXIT_FAILURE, "could not open file");

  /* Read player */
  disc_t player = EMPTY_DISC;
  bool comment = false;
  int ch;
  do { /* until we find the player character or OEF */
    ch = getc (fd);
    if (comment) {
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
      case '\n':
        break;

      case EOF:
        fclose (fd);
        errx (EXIT_FAILURE, "error: player is missing");

      case BLACK_DISC:
      case WHITE_DISC:
        player = ch;
        break;

      default:
        fclose (fd);
        errx (EXIT_FAILURE, "error: invalid player character '%c'", ch);
    }
  } while (ch != EOF && player == EMPTY_DISC);

  /* Read board */
  disc_t first_row[MAX_BOARD_SIZE];
  board_t* board = NULL;
  size_t row = 0;
  size_t column = 0;
  size_t size = MAX_BOARD_SIZE;
  do { /* until the EOF */
    ch = getc (fd);
    if (comment) {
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
        break;

      case EOF:
        if (row == 0) {
          board_free (board);
          fclose (fd);
          if (column == 0) {
            errx (EXIT_FAILURE, "error: board is missing");
          }
          errx (EXIT_FAILURE, "error: board has only 1 row");
        }
        if (column == size) {
          column = 0;
          row++;
        }
        if (row < size) {
          board_free (board);
          fclose (fd);
          if (column > 0 && column < size) {
            errx (EXIT_FAILURE, "error: row %ld is too short", row);
          }
          errx (EXIT_FAILURE, "error: board has too few rows");
        }
        break;

      case '\n':
        if (column == 0)
          break;
        if (column < MIN_BOARD_SIZE || (row != 0 && column < size)) {
          board_free (board);
          fclose (fd);
          errx (EXIT_FAILURE, "error: row %ld is too short", row);
        }
        if (column % 2 != 0) {
          board_free (board);
          fclose (fd);
          errx (EXIT_FAILURE, "error: %ld is not a valid number of columns",
              column);
        }
        if (row == 0) {
          size = column;
          board = board_alloc (size, player);
          if (board == NULL) {
            fclose (fd);
            errx (EXIT_FAILURE, "error: out of memory");
          }
          for (size_t column = 0; column < size; column++)
            board_set (board, first_row[column], 0, column);
        }
        column = 0;
        row++;
        break;

      case BLACK_DISC:
      case WHITE_DISC:
      case EMPTY_DISC:
        if (column >= MAX_BOARD_SIZE || column >= size) {
          board_free (board);
          fclose (fd);
          errx (EXIT_FAILURE, "error: row %ld is too long", row);
        }
        if (row >= MAX_BOARD_SIZE || row >= size) {
          board_free (board);
          fclose (fd);
          errx (EXIT_FAILURE, "error: board has too many rows");
        }

        if (row == 0)
          first_row[column] = ch;
        else
          board_set(board, ch, row, column);

        column++;
        break;

      default:
        board_free (board);
        fclose (fd);
        errx (EXIT_FAILURE, "error: invalid character '%c' in row %ld",
            ch, row);
    }
  } while (ch != EOF);

  fclose (fd);
  return board;
}


int main (int argc, char* argv[]) {
  int optc;
  const char* opts = "t:s:b::w::cvVh";

  const struct option long_opts[] = {
    { "size",     required_argument, NULL, 's' },
    { "timeout",  required_argument, NULL, 't' },
    { "black-ai", optional_argument, NULL, 'b' },
    { "white-ai", optional_argument, NULL, 'w' },
    { "contest",  no_argument,       NULL, 'c' },
    { "verbose",  no_argument,       NULL, 'v' },
    { "version",  no_argument,       NULL, 'V' },
    { "help",     no_argument,       NULL, 'h' },
    { NULL,       0,                 NULL,  0  }
  };

  size_t board_size = DEFAULT_BOARD_SIZE;
  tactic_t tactics[NUMBER_OF_TACTICS] = {
    tactic_human, tactic_random, tactic_minimax_ab, tactic_iterative_deepening,
    tactic_stability_deepening, tactic_hybrid
  };
  int black_tactic = DEFAULT_TACTIC;
  int white_tactic = DEFAULT_TACTIC;
  bool contest_mode = false;

  while ((optc = getopt_long (argc, argv, opts, long_opts, NULL)) != -1) {
    switch (optc) {
      case 's': /* size */
        board_size = atoi (optarg) * 2;
        if (board_size < MIN_BOARD_SIZE || board_size > MAX_BOARD_SIZE)
          errx (EXIT_FAILURE, "invalid argument '%s' for option '%s'",
                optarg, "size");
        break;

      case 't': /* timeout */
        player_timeout = atoi (optarg);
        if (player_timeout < 1)
          errx (EXIT_FAILURE, "invalid argument '%s' for option '%s'", optarg, "timeout");
        break;

      case 'b': /* black AI */
        if (optarg == NULL)
          break;
        black_tactic = atoi (optarg);
        if (black_tactic < 0 || black_tactic >= NUMBER_OF_TACTICS)
          errx (EXIT_FAILURE, "invalid argument '%s' for option '%s'",
                optarg, "black-ai");
        break;

      case 'w': /* white AI */
        if (optarg == NULL)
          break;
        white_tactic = atoi (optarg);
        if (white_tactic < 0 || white_tactic >= NUMBER_OF_TACTICS)
          errx (EXIT_FAILURE, "invalid argument '%s' for option '%s'",
              optarg, "white-ai");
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
        fprintf (stdout,
          "Usage: reversi ([-s SIZE|-b[N]|-w[N]|-c|-v|-V|-h] [FILE])\n"
          "Play a reversi game with human or program players.\n"
          "  -s, --size SIZE        board size (min=%d, max=%d (default=%d))\n"
          "  -t, --timeout SECONDS  set AI timeout (default: %d)\n"
          "  -b[N], --black-ai[=N]  set tactic of black player (default: %d)\n"
          "  -w[N], --white-ai[=N]  set tactic of white player (default: %d)\n"
          "  -c, --contest          enable 'contest' mode\n"
          "  -v, --verbose          verbose output\n"
          "  -V, --version          display version and exit\n"
          "  -h, --help             display this help and exit\n"
          "\n",
          MIN_BOARD_SIZE / 2, MAX_BOARD_SIZE / 2, DEFAULT_BOARD_SIZE / 2,
          DEFAULT_TIMEOUT, DEFAULT_TACTIC, DEFAULT_TACTIC);

        fprintf (stdout, "Tactics list: ");
        for (size_t i = 0; i < NUMBER_OF_TACTICS; i++) {
          if (i != 0)
            fprintf (stdout, ", ");
          fprintf (stdout, "%s (%ld)", tactics[i].name, i);
        }
        fprintf (stdout, "\n");

        return EXIT_SUCCESS;

      default:
        fputs ("Try `reversi --help' for more information.\n", stderr);
        return EXIT_FAILURE;
    }
  }

  board_t* board;
  if (optind < argc) {
    char* pathname = argv[optind];
    if (access (pathname, R_OK))
      err (EXIT_FAILURE, "%s", pathname);
    board = file_parser (pathname);
  } else
    board = board_init (board_size);
  if (board == NULL)
    err (EXIT_FAILURE, "out of memory");

  initialize_seed ();

  if (contest_mode) {
    move_t move = tactics[CONTEST_TACTIC].func (board);
    printf ("%c%ld\n", (char) ('a' + move.column), move.row + 1);
  } else
    game (tactics[black_tactic], tactics[white_tactic], board);

  board_free (board);

  return EXIT_SUCCESS;
}
