#include "player.h"

#include <stdlib.h>


move_t random_player (board_t* board) {
  move_t move = { 0, 0 };
  if (board == NULL)
    return move;

  size_t n = board_count_player_moves (board);
  int r = rand () % n;
  for (int i = 0; i < r; i++)
    move = board_next_move (board);
  return move;
}
