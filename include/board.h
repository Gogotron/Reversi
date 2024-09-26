#ifndef BOARD_H
#define BOARD_H

#include <stddef.h>
#include <stdio.h>


/* Min/Max width board */
#define MIN_BOARD_SIZE 2
#define MAX_BOARD_SIZE 10
#define DEFAULT_BOARD_SIZE 8


/* Board discs */
typedef enum {
  BLACK_DISC = 'X',
  WHITE_DISC = 'O',
  EMPTY_DISC = '_',
  HINT_DISC = '*'
} disc_t;


/* A move in the reversi game */
typedef struct {
  size_t row;
  size_t column;
} move_t;


/* Store the score of a game */
typedef struct {
  unsigned short black;
  unsigned short white;
} score_t;


/* Base bitboard type */
typedef unsigned __int128 bitboard_t;

#endif /* BOARD_H */
