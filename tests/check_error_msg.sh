#!/usr/bin/sh

EXECUTABLE="../reversi"

if [ ! -f "${EXECUTABLE}" ]
then
	echo "${EXECUTABLE} doesn't exist"
	exit 1
fi

for file in board_parser/*.fail
do
	echo "${file}"
	cat "${file}"
	"${EXECUTABLE}" "${file}"
	echo
done
