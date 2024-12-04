INC_DIR = ../include
CFLAGS = -Wall -Wextra -std=c11 -O2 -g
CPPFLAGS = -I$(INC_DIR) -D_GNU_SOURCE
LDFLAGS = 

all: reversi

reversi: reversi.o player.o board.o
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $^ $(LDFLAGS)

reversi.o: reversi.c reversi.h $(INC_DIR)/player.h $(INC_DIR)/board.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -c -o $@ $<

player.o: player.c $(INC_DIR)/player.h $(INC_DIR)/board.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -c -o $@ $<

board.o: board.c $(INC_DIR)/board.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -c -o $@ $<

clean:
	@rm -f *.o reversi

help:
	@echo "Makefile usage :"
	@echo "- make [all]	run the whole build of \`reversi'"
	@echo "- make reversi	build the executable file from \`reversi.c'"
	@echo "- make clean	remove all files produced by compilation"
	@echo "- make help	display this help"

.PHONY: all clean help
