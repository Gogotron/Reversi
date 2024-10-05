INC_DIR = ../include
CFLAGS = -Wall -Wextra -std=c11 -O2
CPPFLAGS = -I$(INC_DIR)
LDFLAGS = 

all: test
	@echo "Success, all tests passed."

test: file_parser bitboard

file_parser:
	@./test_parser.sh | \
		sed 's/failed/\x1b[0;31mFAILED\x1b[m/' | \
		sed 's/passed/\x1b[0;32mpassed\x1b[m/'

bitboard: board_tests
	@./board_tests

board_tests: board_tests.o ../src/board.o
	$(CC) -std=c11 -g -o $@ $^

board_tests.o: board_tests.c $(INC_DIR)/board.h
	$(CC) -std=c11 -g $(CPPFLAGS) -c -o $@ $<

board.o:
	$(MAKE) -C ../src $@

.PHONY: all test file_parser bitboard
