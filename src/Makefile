CFLAGS = -Wall -Wextra -std=c11 -O2
CPPFLAGS = -I../include/
LDFLAGS = 

all: reversi

reversi: reversi.o board.o
	$(CC) $(CFLAGS) $(CPPFLAGS) -o reversi reversi.o board.o $(LDFLAGS)

reversi.o: reversi.c reversi.h ../include/board.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -c -o reversi.o reversi.c

board.o: board.c ../include/board.h
	$(CC) $(CFLAGS) $(CPPFLAGS) -c -o board.o board.c

clean:
	@rm -f *.o reversi

help:
	@echo "Makefile usage :"
	@echo "- make [all] run the whole build of \`reversi'"
	@echo "- make reversi build the executable file from \`reversi.c'"
	@echo "- make clean remove all files produced by compilation"
	@echo "- make help display this help"

.PHONY: all clean help
