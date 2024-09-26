#include "board.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include <err.h>


#define DIRECTIONS 8


static board_t* file_parser (const char* filename);
static void parser_error (FILE* fd, board_t* board, const char* errmsg);
static char read_character (FILE* fd);
static char discard_comment (FILE* fd);
static disc_t read_player (FILE* fd);
static board_t* read_first_row (FILE* fd, const disc_t player);
static void read_row (FILE* fd, board_t* board, const size_t row);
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


board_t* board_alloc (const size_t size, const disc_t player) {
  board_t* board = malloc (sizeof (board_t));
  if (board == NULL) return NULL;

  board->size = size;
  board->player = player;
  board->black = 0;
  board->white = 0;
  board->move = 0;
  board->next_move = 0;
  
  return board;
}


void board_free (board_t* board) {
  free (board);
}


board_t* board_init (const size_t size) {
  board_t* board = board_alloc (size, BLACK_DISC);
  if (board == NULL) return NULL;

  bitboard_t top_left = set_bitboard (size, size / 2 - 1, size / 2 - 1);
  board->black = shift_east(size, top_left) + shift_south(size, top_left);
  board->white = top_left + shift_sw (size, top_left);

  return board;
}


board_t* board_copy (const board_t* board) {
  board_t* new_board = board_alloc (board->size, board->player);
  if (new_board == NULL) return NULL;

  new_board->black = board->black;
  new_board->white = board->white;
  new_board->move = board->move;
  new_board->next_move = board->next_move;

  return new_board;
}


size_t board_size (const board_t* board) {
  return board->size;
}


disc_t board_player (const board_t* board) {
  return board->player;
}


void board_set_player (board_t* board, const disc_t player) {
  board->player = player;
}


disc_t board_get (const board_t* board,
                  const size_t row, const size_t column) {
  if (row >= board->size || column >= board->size)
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
  if (row < board->size && column < board->size) {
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
      case HINT_DISC:
        err (EXIT_FAILURE, "setting HINT_DISC is undefined");
    }
  }
}


score_t board_score (const board_t* board) {
  score_t score = { 0, 0 };
  bitboard_t mask = 1;
  for (size_t i = 0; i < board->size; i++) {
    for (size_t j = 0; j < board->size; j++) {
      if (board->black & mask)
        score.black++;
      else if (board->white & mask)
        score.white++;
      mask <<= 1;
    }
    mask <<= 1;
  }
  return score;
}


/* TODO and refactor */
int board_print (const board_t* board, FILE* fd) {
  int ret_val;
  int chars_printed = 0;

  char row[board->size * 2 + 1];
  for (size_t i = 0; i < board->size; i++) {
    row[i * 2] = ' ';
    row[i * 2 + 1] = 'A' + i;
  }
  row[board->size * 2] = '\0';

  ret_val = fprintf(fd, "'%c' player's turn.\n\n  %s\n", board->player, row);
  if (ret_val == EOF) return -1;
  chars_printed += ret_val;

  for (size_t i = 0; i < board->size; i++) {
    for (size_t j = 0; j < board->size; j++)
      row[j * 2 + 1] = board->board[i][j];

    ret_val = fprintf(fd, "%2ld%s\n", i + 1, row);
    if (ret_val == EOF) return -1;
    chars_printed += ret_val;
  }

  score_t score = board_score (board);
  ret_val = fprintf(fd, "\nScore: '%c' = %d, '%c' = %d\n",
                    BLACK_DISC, score.black,
                    WHITE_DISC, score.white);
  if (ret_val == EOF) return -1;
  chars_printed += ret_val;

  return chars_printed;
}


static board_t* file_parser (const char* filename) {
  FILE* fd  = fopen (filename, "r");
  if (fd == NULL)
    parser_error (NULL, NULL, "could not open file");

  disc_t player = read_player (fd);
  board_t* board = read_first_row (fd, player);
  if (board == NULL)
    parser_error (fd, NULL, "out of memory");
  size_t size = board->size;

  for (size_t i = 1; i < size; i++)
    read_row (fd, board, i);

  char ch;
  do { /* Ignore all empty lines */
    ch = read_character (fd);
  } while (ch == '\n');
  if (ch != EOF)
    parser_error (fd, board, "too many lines");

  fclose (fd);
  return board;
}


static void parser_error (FILE* fd, board_t* board, const char* errmsg) {
  fclose (fd);
  board_free (board);
  fprintf (stderr, "error: %s\n", errmsg);
  exit (EXIT_FAILURE);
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


static char discard_comment (FILE* fd) {
  char ch;
  do {
    ch = fgetc (fd);
  } while (ch != '\n' && ch != EOF);
  return ch;
}


static disc_t read_player (FILE* fd) {
  char ch;
  do { /* Ignore all empty lines */
    ch = read_character (fd);
  } while (ch == '\n');
  if (ch ==  EOF)
    parser_error (fd, NULL, "player is missing");

  if (ch != BLACK_DISC && ch != WHITE_DISC)
    parser_error (fd, NULL, "player is incorrect");
  return ch;
}


static board_t* read_first_row (FILE* fd, const disc_t player) {
  char ch;
  size_t size;
  disc_t row[MAX_BOARD_SIZE];

  do { /* Ignore all empty lines */
    ch = read_character (fd);
  } while (ch == '\n');
  if (ch == EOF)
    parser_error (fd, NULL, "board is missing");

  for (size = 0; size < MAX_BOARD_SIZE; size++) {
    switch (ch) {
      case BLACK_DISC:
      case WHITE_DISC:
      case EMPTY_DISC:
        row[size] = ch;
        break;
      case '\n':
        goto line_end;
      default:
        parser_error (fd, NULL, "wrong character");
    }
    ch = read_character (fd);
    if (ch == EOF)
      parser_error (fd, NULL, "board only has 1 row");
  }
  if (ch != '\n')
    parser_error (fd, NULL, "1st row has too many columns");
  line_end:
  if (size % 2 != 0 || size < MIN_BOARD_SIZE || size > MAX_BOARD_SIZE)
    parser_error (fd, NULL, "invalid number of rows");

  board_t* board = board_alloc (size, player);
  if (board == NULL) return NULL;
  for (size_t i = 0; i < size; i++)
    board->board[0][i] = row[i];

  return board;
}


static void read_row (FILE* fd, board_t* board, const size_t row) {
  char ch;
  do { /* Ignore all empty lines */
    ch = read_character (fd);
  } while (ch == '\n');

  for (size_t i = 0; i < board->size; i++) {
    switch (ch) {
      case EOF:
      case '\n':
        if (i != 0)
          parser_error (fd, board, "row is too short");
        break;
      case BLACK_DISC:
      case WHITE_DISC:
      case EMPTY_DISC:
        board->board[row][i] = ch;
        break;
      default:
        parser_error (fd, board, "invalid character");
    }
    ch = read_character (fd);
  }
  if ( ch != '\n' && ch != EOF)
    parser_error (fd, board, "row is too long");
}


board_t* board_parse (const char* filename) {
  return file_parser (filename);
}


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
