INC_DIR = ../include
CFLAGS = -Wall -Wextra -std=c11 -O2
CPPFLAGS = -I$(INC_DIR)
LDFLAGS = 

all: reversi file_parsing board_tests

reversi: reversi.o player.o board.o
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $^ $(LDFLAGS)

reversi.o: reversi.c reversi.h $(INC_DIR)/board.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -c -o $@ $<

board.o: board.c $(INC_DIR)/board.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -c -o $@ $<

player.o: player.c $(INC_DIR)/player.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -c -o $@ $<

board_tests: board_tests.o board.o
	$(CC) -std=c11 -g -o $@ $^

board_tests.o: board_tests.c $(INC_DIR)/board.h
	$(CC) -std=c11 -g $(CPPFLAGS) -c -o $@ $<

file_parsing: file_parsing.o player.o board.o
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $^ $(LDFLAGS)

file_parsing.o: reversi.c reversi.h $(INC_DIR)/board.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -DTEST_PARSER -c -o $@ $<

clean:
	@rm -f *.o reversi file_parsing board_tests

help:
	@echo "Makefile usage :"
	@echo "- make [all] run the whole build of \`reversi'"
	@echo "- make reversi build the executable file from \`reversi.c'"
	@echo "- make clean remove all files produced by compilation"
	@echo "- make help display this help"

.PHONY: all clean help
