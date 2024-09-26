#include "board.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include <err.h>


#define DIRECTIONS 8


static bitboard_t set_bitboard (
    const size_t size, const size_t row, const size_t column);
static bitboard_t shift_north (const size_t size, const bitboard_t bitboard);
static bitboard_t shift_south (const size_t size, const bitboard_t bitboard);
static bitboard_t shift_east (const size_t size, const bitboard_t bitboard);
static bitboard_t shift_west (const size_t size, const bitboard_t bitboard);
static bitboard_t shift_nw (const size_t size, const bitboard_t bitboard);
static bitboard_t shift_sw (const size_t size, const bitboard_t bitboard);
static bitboard_t shift_se (const size_t size, const bitboard_t bitboard);
static bitboard_t shift_ne (const size_t size, const bitboard_t bitboard);

/* Array of function pointers on directions */
static bitboard_t (*shifts[DIRECTIONS]) (const size_t, const bitboard_t) =
{ shift_north, shift_south, shift_east, shift_west,
  shift_nw, shift_sw, shift_se, shift_ne };


/* Internal board_t structure (hiden from the outside) */
struct board_t {
  size_t size;
  disc_t player;
  bitboard_t black;
  bitboard_t white;
  bitboard_t move;
  bitboard_t next_move;
};


static bitboard_t set_bitboard (
    const size_t size, const size_t row, const size_t column) {
  int index = column + row * (size + 1); /* watch out for the separating bit */
  return 1 << index;
}


static bitboard_t shift_north (const size_t size, const bitboard_t bitboard) {
  return bitboard >> (size + 1);
}


static bitboard_t shift_south (const size_t size, const bitboard_t bitboard) {
  return bitboard << (size + 1);
}


static bitboard_t shift_east (const size_t size, const bitboard_t bitboard) {
  return bitboard >> 1;
}


static bitboard_t shift_west (const size_t size, const bitboard_t bitboard) {
  return bitboard << 1;
}


static bitboard_t shift_nw (const size_t size, const bitboard_t bitboard) {
  return bitboard >> size;
}


static bitboard_t shift_sw (const size_t size, const bitboard_t bitboard) {
  return bitboard << (size + 2);
}


static bitboard_t shift_se (const size_t size, const bitboard_t bitboard) {
  return bitboard << size;
}


static bitboard_t shift_ne (const size_t size, const bitboard_t bitboard) {
  return bitboard >> (size + 2);
}
