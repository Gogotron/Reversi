CFLAGS = -Wall -Wextra -std=c11 -O2
CPPFLAGS = -I../include/
LDFLAGS = 

all: reversi

reversi: reversi.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o reversi reversi.c

clean:
	@rm -f *.o reversi

help:
	@echo "Makefile usage :"
	@echo "- make [all] run the whole build of \`reversi'"
	@echo "- make reversi build the executable file from \`reversi.c'"
	@echo "- make clean remove all files produced by compilation"
	@echo "- make help display this help"

.PHONY: all clean help
