#include "board.h"
#include "reversi.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <err.h>
#include <getopt.h>


bool contest_mode = false;
bool verbose = false;


void unrecognized_option (void) {
  fputs ("Try `reversi --help' for more information.\n", stdout);
  exit (EXIT_SUCCESS);
}


int main (int argc, char* argv[]) {
  int optc;
  char* opts = "s:b:w:cvVh";

  const struct option long_opts[] = {
    { "size",     required_argument, NULL, 's' },
    { "black-ai", required_argument, NULL, 'b' },
    { "white-ai", required_argument, NULL, 'w' },
    { "contest",  no_argument,       NULL, 'c' },
    { "verbose",  no_argument,       NULL, 'v' },
    { "version",  no_argument,       NULL, 'V' },
    { "help",     no_argument,       NULL, 'h' },
  };

  size_t board_size = DEFAULT_BOARD_SIZE;
  int black_tactic = 0;
  int white_tactic = 0;


  while ( (optc = getopt_long (argc, argv, opts, long_opts, NULL)) != -1) {
    switch (optc) {
      case 's': /* size */
        board_size = atoi (optarg) * 2;
        if (board_size < MIN_BOARD_SIZE || board_size > MAX_BOARD_SIZE)
          unrecognized_option();
        break;
      case 'b': /* black AI */
        black_tactic = atoi (optarg);
        if (black_tactic < 0 || black_tactic > 2)
          unrecognized_option();
        break;
      case 'w': /* white AI */
        white_tactic = atoi (optarg);
        if (white_tactic < 0 || white_tactic > 2)
          unrecognized_option();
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
      case 'h': /* help*/
        fputs ("Usage: reversi ([-s SIZE|-b[N]|-w[N]|-c|-v|-V|-h] [FILE])\n"
                "Play a reversi game with human or program players.\n"
                "  -s, --size SIZE        board size (min=1, max=5 (default=4))\n"
                "  -b[N], --black-ai[=N]  set tactic of black player (default: 0)\n"
                "  -w[N], --white-ai[=N]  set tactic of white player (default: 0)\n"
                "  -c, --contest          enable 'contest' mode\n"
                "  -v, --verbose          verbose output\n"
                "  -V, --version          display version and exit\n"
                "  -h, --help             display this help and exit\n"
                "\n"
                "Tactics list: human (0), random (1), minimax (2)\n", stdout);
        exit (EXIT_SUCCESS);
      default:
        unrecognized_option();
    }
  }

  if (optind < argc) {
    char* pathname = argv[optind];
    if (access (pathname, R_OK)) {
      err (EXIT_FAILURE, "%s", pathname);
    }
  }

  board_t* board = board_init (board_size);
  if (board == NULL) err (EXIT_FAILURE, "out of memory");

  board_print (board, stdout);

  board_free (board);

  return EXIT_SUCCESS;
}
