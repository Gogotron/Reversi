all: report.pdf

report: report.pdf

report.pdf: report.tex
	pdflatex -interaction=batchmode $^

clean:
	@rm -f report.pdf *.aux *.log

help:
	@echo "Makefile usage :"
	@echo "- make [all]	run the target \`report'"
	@echo "- make report	compile the pdf file"
	@echo "- make clean	remove all files produced by compilation"
	@echo "- make help	display this help"

.PHONY: all report clean help
