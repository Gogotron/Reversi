INC_DIR = ../include
SRC_DIR = ../src
CFLAGS = -Wall -Wextra -std=c11 -g
CPPFLAGS = -I$(INC_DIR)
LDFLAGS = 

all: test

test: board_tests
	@python run_tests.py

file_parser:
	@./parser_tests.sh | \
		sed 's/failed/\x1b[0;31mFAILED\x1b[m/' | \
		sed 's/passed/\x1b[0;32mpassed\x1b[m/'

bitboard: board_tests
	@./board_tests | \
		sed 's/failed/\x1b[0;31mFAILED\x1b[m/' | \
		sed 's/passed/\x1b[0;32mpassed\x1b[m/'

board_tests: board_tests.o $(SRC_DIR)/board.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

board_tests.o: board_tests.c $(INC_DIR)/board.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -c -o $@ $<

clean:
	@rm -f *.o reversi board_tests

.PHONY: all test file_parser bitboard clean
