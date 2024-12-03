#include "board.h"

#include <stdlib.h>
#include <stdint.h>


#define UNUSED __attribute__((unused))
#define DIRECTIONS 8
#define NOT_UPDATED ((bitboard_t) -1)


/* Base bitboard type */
typedef unsigned __int128 bitboard_t;


/* Internal board_t structure (hidden from the outside) */
struct board_t {
  size_t size;
  disc_t player;
  bitboard_t black;
  bitboard_t white;
  bitboard_t moves;
  bitboard_t next_move;
  bitboard_t stable_black;
  bitboard_t stable_white;
};


static bitboard_t set_bitboard (const size_t size,
                                const size_t row, const size_t column) {
  int index = column + row * (size + 1);
  return (bitboard_t) 1 << index;
}


static bitboard_t shift_north (const size_t size, const bitboard_t bitboard) {
  return bitboard >> (size + 1);
}


static bitboard_t shift_south (const size_t size, const bitboard_t bitboard) {
  return bitboard << (size + 1);
}


static bitboard_t shift_east (const size_t UNUSED size,
                              const bitboard_t bitboard) {
  return bitboard << 1;
}


static bitboard_t shift_west (const size_t UNUSED size,
                              const bitboard_t bitboard) {
  return bitboard >> 1;
}


static bitboard_t shift_nw (const size_t size, const bitboard_t bitboard) {
  return bitboard >> (size + 2);
}


static bitboard_t shift_sw (const size_t size, const bitboard_t bitboard) {
  return bitboard << size;
}


static bitboard_t shift_se (const size_t size, const bitboard_t bitboard) {
  return bitboard << (size + 2);
}


static bitboard_t shift_ne (const size_t size, const bitboard_t bitboard) {
  return bitboard >> size;
}


/* Array of function pointers on directions */
static bitboard_t (*shifts[DIRECTIONS]) (const size_t, const bitboard_t) =
{ shift_north, shift_ne, shift_east, shift_se,
  shift_south, shift_sw, shift_west, shift_nw };


/* The SWAR algorithm for 64 bits, based on the implementation for 32 bits
 * found here:
 * https://www.playingwithpointers.com/blog/swar.html */
static size_t swar64 (const uint64_t bits) {
  uint64_t i = bits - ((bits >> 1) & 0x5555555555555555);
  i = (i &  0x3333333333333333) + ((i >> 2)
      &  0x3333333333333333);
  return (((i + (i >> 4)) &  0x0F0F0F0F0F0F0F0F)
      *  0x0101010101010101) >> (64 - 8);
}


/* It is possible to implement this for `__int128`, but the resulting code is
 * inelegant and harder to read, due to the impossibility of declaring 128 bit
 * integer constants. The resulting assembly code is also slightly longer. */
static size_t bitboard_popcount(const bitboard_t bitboard) {
  size_t upper = swar64 (bitboard >> 64);
  size_t lower = swar64 (bitboard);
  return upper + lower;
}


/* These numbers are those corresponding to a mask of the bits on the nxn
 * board, for different board sizes. For example, the third one, n=2, is 110110
 * (LSB first). C doesn't allow declaring 128 bit integer literals, so we split
 * them into their base 2^64 representation. We only store the mask for valid
 * board sizes, for the others we just have a 0. */
static const bitboard_t full[MAX_BOARD_SIZE + 1] = {
  0,
  0, 0x1b,
  0, 0x7bdef,
  0, 0x1fbf7efdfbf,
  0, ((bitboard_t) 0x7f << 64) | 0xbfdfeff7fbfdfeff,
  0, ((bitboard_t) 0x1ffbff7feffd << 64) | 0xffbff7feffdffbff,
};


static bitboard_t compute_moves (const size_t size, const bitboard_t player,
                                 const bitboard_t opponent) {
  bitboard_t empty = ~(player | opponent) & full[size];
  bitboard_t moves = 0;

  for (size_t dir = 0; dir < DIRECTIONS; dir++) {
    bitboard_t candidates = opponent & shifts[dir] (size, player);

    while (candidates) {
      moves |= empty & shifts[dir] (size, candidates);
      candidates = opponent & shifts[dir] (size, candidates);
    }
  }
  return moves;
}


board_t* board_alloc (const size_t size, const disc_t player) {
  if (size % 2 != 0 || size < MIN_BOARD_SIZE || size > MAX_BOARD_SIZE)
    return NULL;

  board_t* board = malloc (sizeof (board_t));
  if (board == NULL)
    return NULL;

  board->size = size;
  board->player = player;
  board->black = 0;
  board->white = 0;
  board->moves = 0;
  board->next_move = 0;
  board->stable_black = 0;
  board->stable_white = 0;
  
  return board;
}


void board_free (board_t* board) {
  free (board);
}


board_t* board_init (const size_t size) {
  board_t* board = board_alloc (size, BLACK_DISC);
  if (board == NULL)
    return NULL;

  bitboard_t top_left = set_bitboard (size, size / 2 - 1, size / 2 - 1);
  board->black = shift_east(size, top_left) | shift_south(size, top_left);
  board->white = top_left | shift_se (size, top_left);

  board->moves = compute_moves (board->size, board->black, board->white);
  board->next_move = board->moves;

  board->stable_black = 0;
  board->stable_white = 0;

  if ((board->black | board->white) == full[board->size])
    board->player = EMPTY_DISC;

  return board;
}


board_t* board_copy (const board_t* board) {
  if (board == NULL)
    return NULL;

  board_t* new_board = board_alloc (board->size, board->player);
  if (new_board == NULL)
    return NULL;

  new_board->black = board->black;
  new_board->white = board->white;
  new_board->moves = board->moves;
  new_board->next_move = board->next_move;
  new_board->stable_black = board->stable_black;
  new_board->stable_white = board->stable_white;

  return new_board;
}


size_t board_size (const board_t* board) {
  if (board == NULL)
    return 0;

  return board->size;
}


disc_t board_player (const board_t* board) {
  if (board == NULL)
    return EMPTY_DISC;

  return board->player;
}


void board_set_player (board_t* board, const disc_t player) {
  if (board == NULL)
    return;

  board->player = player;
  board->moves = NOT_UPDATED;
}


disc_t board_get (const board_t* board,
                  const size_t row, const size_t column) {
  if (board == NULL || row >= board->size || column >= board->size)
    return EMPTY_DISC;

  bitboard_t mask = set_bitboard (board->size, row, column);
  if (board->black & mask)
    return BLACK_DISC;

  if (board->white & mask)
    return WHITE_DISC;

  return EMPTY_DISC;
}


void board_set (board_t* board, const disc_t disc,
                const size_t row, const size_t column) {
  if (board == NULL || row >= board->size || column >= board->size)
    return;

  bitboard_t mask = set_bitboard (board->size, row, column);
  switch (disc) {
    case BLACK_DISC:
      board->black |= mask;
      board->white &= ~mask;
      break;

    case WHITE_DISC:
      board->white |= mask;
      board->black &= ~mask;
      break;

    case EMPTY_DISC:
      board->white &= ~mask;
      board->black &= ~mask;
      break;

    default:
      return;
  }
  board->moves = NOT_UPDATED;
  board->stable_black = 0;
  board->stable_white = 0;
}


score_t board_score (const board_t* board) {
  if (board == NULL)
    return (score_t) { 0, 0 };

  score_t score;
  score.black = bitboard_popcount (board->black);
  score.white = bitboard_popcount (board->white);
  return score;
}


int board_print (const board_t* board, FILE* fd) {
  if (board == NULL)
    return -1;

  bitboard_t moves = 0;
  if (board->moves == NOT_UPDATED)
    moves = board->player == BLACK_DISC
            ? compute_moves (board->size, board->black, board->white)
            : compute_moves (board->size, board->white, board->black);
  else
    moves = board->moves;

  int retval;
  int chars_printed = 0;

  disc_t player = board->player;
  if (player != EMPTY_DISC) {
    retval = fprintf (fd, "'%c' player's turn.\n\n", player);
    if (retval < 0)
      return -1;
    chars_printed += retval;
  }

  retval = fprintf (fd, "  ");
  if (retval < 0)
    return -1;
  chars_printed += retval;

  size_t size = board_size (board);
  /* Write top row of letters */
  for (size_t column = 0; column < size; column++) {
    retval = fprintf (fd, " %c", (char) ('A' + column));
    if (retval < 0)
      return -1;
    chars_printed += retval;
  }
  retval = fprintf (fd, "\n");
  if (retval < 0)
    return -1;
  chars_printed += retval;

  bitboard_t mask = 1;
  for (size_t row = 0; row < size; row++) {
    /* Write left row index */
    retval = fprintf (fd, "%2ld", row + 1);
    if (retval < 0)
      return -1;
    chars_printed += retval;
    /* Write row */
    for (size_t column = 0; column < size; column++) {
      disc_t disc = EMPTY_DISC;
      if (board->black & mask)
        disc = BLACK_DISC;
      else if (board->white & mask)
        disc = WHITE_DISC;
      else if (moves & mask)
        disc = HINT_DISC;

      retval = fprintf (fd, " %c", disc);
      if (retval < 0)
        return -1;
      chars_printed += retval;
      mask <<= 1;
    }
    retval = fprintf (fd, "\n");
    if (retval < 0)
      return -1;
    chars_printed += retval;
    mask <<= 1;
  }

  score_t score = board_score (board);
  retval = fprintf (fd,
      "Score: '%c' = %d, '%c' = %d\n",
      BLACK_DISC, score.black, WHITE_DISC, score.white);
  if (retval < 0)
    return -1;
  chars_printed += retval;

  return chars_printed;
}


size_t board_count_player_moves (board_t* board) {
  if (board == NULL)
    return 0;

  if (board->moves == NOT_UPDATED) {
    switch (board->player) {
      case BLACK_DISC:
        board->moves = compute_moves (board->size, board->black, board->white);
        break;

      case WHITE_DISC:
        board->moves = compute_moves (board->size, board->white, board->black);
        break;

      default:
        board->moves = 0;
        board->next_move = board->moves;
        return 0;
    }
    board->next_move = board->moves;
  }

  return bitboard_popcount (board->moves);
}


bool board_is_move_valid (const board_t* board, const move_t move) {
  if (board == NULL || move.row >= board->size || move.column >= board->size
      || board->player == EMPTY_DISC)
    return false;

  bitboard_t mask = set_bitboard(board->size, move.row, move.column);
  return board->moves & mask;
}


bool board_play (board_t* board, const move_t move) {
  if (board == NULL)
    return false;

  bitboard_t* player;
  bitboard_t* opponent;
  switch (board->player) {
    case BLACK_DISC:
      player = &(board->black);
      opponent = &(board->white);
      break;

    case WHITE_DISC:
      player = &(board->white);
      opponent = &(board->black);
      break;

    default:
      return false;
  }

  if (board->moves == NOT_UPDATED)
    board->moves = compute_moves (board->size, *player, *opponent);

  if (!board_is_move_valid (board, move))
    return false;

  bitboard_t move_mask = set_bitboard (board->size, move.row, move.column);
  bitboard_t flipped = 0;
  for (size_t dir = 0; dir < DIRECTIONS; dir++) {
    bitboard_t prev_line = 0;
    bitboard_t line = shifts[dir] (board->size, move_mask);

    while (line != prev_line && (line | *opponent) == *opponent) {
      prev_line = line;
      line = prev_line | shifts[dir] (board->size, prev_line);
    }
    if (line & *player)
      flipped |= line;
  }
  *player |= move_mask | flipped;
  *opponent &= ~flipped;

  board->moves = compute_moves (board->size, *opponent, *player);
  board->next_move = board->moves;

  if (!board->moves) {
    board->moves = compute_moves (board->size, *player, *opponent);
    board->next_move = board->moves;
    if (!board->moves)
      board->player = EMPTY_DISC;
    return true;
  }

  if (board->player == BLACK_DISC)
    board->player = WHITE_DISC;
  else
    board->player = BLACK_DISC;

  return true;
}


/* We use the 64-bit built-in LSB function to find the index of the LSB in out
 * 128-bit integers, by splitting them into 2 64-bit integers and applying the
 * 64-bit LSB on the first sub-integer that is non-zero. This may be
 * generalized to greater multiples of 64.
 * This method is 3% faster than the previously used binary search algorithm.
 * If b is 0, the result is undefined. */
static int fast_LSB (const bitboard_t b) {
  if ((uint64_t) b)
    return __builtin_ctzll ((uint64_t) b);

  return __builtin_ctzll ((uint64_t) (b >> 64)) + 64;
}


move_t board_next_move (board_t* board) {
  if (board == NULL)
    return (move_t) { board->size, board->size };

  if (!board->next_move)
    board->next_move = board->moves;

  int exp = fast_LSB (board->next_move);
  board->next_move &= ~((bitboard_t) 1 << exp);

  move_t move;
  move.row = exp / (board->size + 1);
  move.column = exp % (board->size + 1);
  return move;
}


/* Performs a diffusion of a given board along all directions. This is useful
 * for calculating neighbours. It might also possible to successively diffuse in
 * only 4 cardinal directions on the same board, to achieve the same result. */
bitboard_t bitboard_diffusion (const size_t size, const bitboard_t bitboard) {
  bitboard_t diffusion = 0;
  for (size_t dir = 0; dir < DIRECTIONS; dir++)
    diffusion |= shifts[dir] (size, bitboard);

  return diffusion;
}


/* A frontier is defined as a disc neighbouring an empty space. We evaluate and
 * return the advantage (or disadvantage) the given player has over their
 * opponent according to this metric. */
int board_frontiers (const board_t* board, const disc_t player) {
  if (board == NULL || player == EMPTY_DISC)
    return 0;

  bitboard_t empty = ~(board->black | board->white) & full[board->size];
  bitboard_t empty_neighbours = bitboard_diffusion (board->size, empty);

  bitboard_t black_frontiers = empty_neighbours & board->black;
  bitboard_t white_frontiers = empty_neighbours & board->white;

  size_t black_frontiers_count = bitboard_popcount (black_frontiers);
  size_t white_frontiers_count = bitboard_popcount (white_frontiers);

  return player == BLACK_DISC
         ? black_frontiers_count - white_frontiers_count
         : white_frontiers_count - black_frontiers_count;
}


/* For a disc to be stable, it must be stable in its 4 directions: vertical,
 * horizontal, and both diagonals. For a disc to be stable in a certain
 * direction, it must either be adjacent to a stable disc or an edge along that
 * direction. It might be faster to precompute the edge masks.
 * If we already know some stable bits we may use them to help calculate the
 * rest in fewer loop iterations.
 * There are some discs which in practice are stable because of full rows of
 * mixed disc types. They are not considered here. */
static bitboard_t bitboard_stable (const size_t size,
                                   const bitboard_t bitboard,
                                   const bitboard_t cache) {
  bitboard_t north_edge = full[size] & ~shift_south(size, full[size]);
  bitboard_t south_edge = full[size] & ~shift_north(size, full[size]);
  bitboard_t east_edge = full[size] & ~shift_west(size, full[size]);
  bitboard_t west_edge = full[size] & ~shift_east(size, full[size]);
  bitboard_t edges = north_edge | south_edge | east_edge | west_edge;

  bitboard_t stable = cache;
  bitboard_t prev_stable;
  do { /* until stable converges, ie: stable == prev_stable */
    prev_stable = stable;

    bitboard_t vertical = shift_north (size, stable) | south_edge
                          | shift_south (size, stable) | north_edge;
    bitboard_t horizontal = shift_east (size, stable) | west_edge
                            | shift_west (size, stable) | east_edge;
    bitboard_t diagonal_1 = shift_nw (size, stable) | shift_se (size, stable)
                            | edges;
    bitboard_t diagonal_2 = shift_ne (size, stable) | shift_sw (size, stable)
                            | edges;

    stable |= vertical & horizontal & diagonal_1 & diagonal_2 & bitboard;
  } while (stable != prev_stable);

  return stable;
}


/* Because a stable disc will be stable for all subsequent board positions, we
 * can cache the bitboards used in this function to speed up their calculation
 * in the future. This limits how much bitboard_stable needs to loop.
 * We evaluate and return the advantage the given player has over their
 * opponent according to this metric. */
int board_stable (board_t* board, const disc_t player) {
  if (board == NULL || player == EMPTY_DISC)
    return 0;

  board->stable_black = bitboard_stable (board->size, board->black,
                                         board->stable_black);
  board->stable_white = bitboard_stable (board->size, board->white,
                                         board->stable_white);

  size_t stable_black_count = bitboard_popcount (board->stable_black);
  size_t stable_white_count = bitboard_popcount (board->stable_white);

  return player == BLACK_DISC
         ? stable_black_count - stable_white_count
         : stable_white_count - stable_black_count;
}


/* Mobility is how many moves a player has available. Fortunately, we calculate
 * this often and have it already in board->moves for one of the players. */
int board_mobility (board_t* board, const disc_t player) {
  if (board == NULL || player == EMPTY_DISC)
    return 0;

  size_t black_move_count;
  size_t white_move_count;

  if (board->player == BLACK_DISC) {
    black_move_count = board_count_player_moves (board);
    bitboard_t white_moves = compute_moves (board->size,
                                            board->white, board->black);
    white_move_count = bitboard_popcount (white_moves);
  } else {
    white_move_count = board_count_player_moves (board);
    bitboard_t black_moves = compute_moves (board->size,
                                            board->black, board->white);
    black_move_count = bitboard_popcount (black_moves);
  }

  return player == BLACK_DISC
         ? black_move_count - white_move_count
         : white_move_count - black_move_count;
}


/* Unstable discs are those that can be flipped by the opponent. We calculate
 * them by first calculating the moves along a given direction, and then
 * backtracking these moves to find which discs they would flip. */
static bitboard_t bitboard_unstable (const size_t size, const bitboard_t player,
                                     const bitboard_t opponent) {
  bitboard_t unstable = 0;
  bitboard_t empty = ~(player | opponent) & full[size];

  for (size_t dir = 0; dir < DIRECTIONS; dir++) {
    bitboard_t moves = 0;

    /* Compute moves along a direction. */
    bitboard_t candidates = player & shifts[dir] (size, opponent);
    while (candidates) {
      moves |= empty & shifts[dir] (size, candidates);
      candidates = player & shifts[dir] (size, candidates);
    }

    /* Backtrack moves along the diametrically opposed direction. */
    size_t back_dir = (dir + DIRECTIONS / 2) % DIRECTIONS;
    moves = shifts[dir] (size, moves);
    while (moves) {
      unstable |= moves;
      moves = player & shifts[back_dir] (size, moves);
    }
  }

  return unstable;
}


int board_unstable (board_t* board, const disc_t player) {
  if (board == NULL || player == EMPTY_DISC)
    return 0;

  bitboard_t unstable_black = bitboard_unstable (board->size, board->black,
                                                 board->white);
  bitboard_t unstable_white = bitboard_unstable (board->size, board->white,
                                                 board->black);

  size_t unstable_black_count = bitboard_popcount (unstable_black);
  size_t unstable_white_count = bitboard_popcount (unstable_white);

  return player == BLACK_DISC
         ? unstable_black_count - unstable_black_count
         : unstable_white_count - unstable_black_count;
}
