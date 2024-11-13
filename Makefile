EXE = reversi

all: build report

build:
	@cd src && $(MAKE)
	@cp -f src/$(EXE) .
	@cp -f src/$(EXE) tests

check: build
	@cd tests && $(MAKE)

report:
	@cd report && $(MAKE)
	@cp -f report/report.pdf .

clean:
	@cd src && $(MAKE) clean
	@cd tests && $(MAKE) clean
	@cd report && $(MAKE) clean
	@rm -f $(EXE)
	@rm -f report.pdf

help:
	@echo "Makefile usage :"
	@echo "- make [all] run the target \`build'"
	@echo "- make build build the executable file \`reversi' recursively in the directory \`src/'"
	@echo "- make report compile the pdf file \`report.pdf' recursively in the directory \`report/'"
	@echo "- make clean remove all files produced by compilation"
	@echo "- make help display this help"

.PHONY: all build report check clean help
