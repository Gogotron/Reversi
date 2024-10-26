#ifndef PLAYER_H
#define PLAYER_H

#include <board.h>


#define NUMBER_OF_TACTICS 3
#define DEFAULT_TACTIC 0


extern int player_timeout;


/* A player function `move_t (*player_func) (board_t *)` returns a chosen move
 * depending on the given board. */
move_t human_player (board_t* board);
move_t random_player (board_t* board);
move_t minimax_ab_player (board_t* board);

extern move_t (*tactics[NUMBER_OF_TACTICS]) (board_t*);

#endif /* PLAYER_H */
