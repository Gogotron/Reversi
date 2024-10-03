#include "reversi.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <err.h>
#include <getopt.h>


#define UNUSED __attribute__((unused))


static bool verbose = false;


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

  size_t board_size = 8;
  int black_tactic = 0;
  int white_tactic = 0;
  /* UNUSED to avoid unnecessary compiler warnings, for now */
  UNUSED bool contest_mode = false;

  while ((optc = getopt_long (argc, argv, opts, long_opts, NULL)) != -1) {
    switch (optc) {
      case 's': /* size */
        board_size = atoi (optarg) * 2;
        /* "Magic numbers" 2 and 10 become macros in the next homework */
        if (board_size < 2 || board_size > 10)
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

  if (optind < argc) {
    char* pathname = argv[optind];
    if (access (pathname, R_OK)) {
      err (EXIT_FAILURE, "%s", pathname);
    }
  }

  return EXIT_SUCCESS;
}
