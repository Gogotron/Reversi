#!/usr/bin/sh

EXECUTABLE="../reversi"

if [ ! -f "${EXECUTABLE}" ]
then
	echo "${EXECUTABLE} doesn't exist"
	exit 1
fi

failed_test=false
for file in board_parser/*.pass
do
	"${EXECUTABLE}" "${file}" 1> /dev/null || {
		echo "Should have passed: ${file}"
		failed_test=true
	}
done

for file in board_parser/*.fail
do
	"${EXECUTABLE}" "${file}" 2> /dev/null && {
		echo "Should have failed: ${file}"
		failed_test=true
	}
done

exit $([ ${failed_test} == false ])
