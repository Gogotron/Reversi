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
	@./board_tests | \
		sed 's/failed/\x1b[0;31mFAILED\x1b[m/' | \
		sed 's/passed/\x1b[0;32mpassed\x1b[m/'

clean:
	rm -f board_tests

.PHONY: all test file_parser bitboard clean
