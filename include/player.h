#ifndef PLAYER_H
#define PLAYER_H

#include <board.h>


extern int player_timeout;


/* A player function `move_t (*player_func) (board_t *)` returns a chosen move
 * depending on the given board. */


typedef struct {
  char* name;
  move_t (*func) (board_t *);
} tactic_t;


extern tactic_t tactic_human;
extern tactic_t tactic_random;
extern tactic_t tactic_minimax;
extern tactic_t tactic_minimax_ab;
extern tactic_t tactic_iterative_deepening;


#endif /* PLAYER_H */
