EXE = reversi

all: build

build:
	@cd src && $(MAKE)
	@cp -f src/$(EXE) .
	@cp -f src/file_parsing tests
	@cp -f src/board_tests tests

check: build
	@cd tests && $(MAKE)

clean:
	@cd src && $(MAKE) clean
	@cd tests && $(MAKE) clean
	@rm -f $(EXE)

help:
	@echo "Makefile usage :"
	@echo "- make [all] run the target \`build'"
	@echo "- make build build the executable file \`reversi' recursively in the directory \`src/'"
	@echo "- make clean remove all files produced by compilation"
	@echo "- make help display this help"

.PHONY: all build check clean help
