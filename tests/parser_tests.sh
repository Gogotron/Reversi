#!/usr/bin/sh

EXECUTABLE=./file_parsing

if [ ! -f "${EXECUTABLE}" ]
then
	echo "${EXECUTABLE} doesn't exist"
	exit 1
fi

failed_test=false
for file in board_parser/*
do
	"${EXECUTABLE}" "${file}" > /dev/null 2>&1
	command_passed="$?"
	[ "${file: -5}" = .pass ]
	should_pass="$?"
	if [ "${command_passed}" = "${should_pass}" ]
	then
		test_status=passed
	else
		test_status=failed
		failed_test=true
	fi
	echo "Checking '$(basename "${file}")': (${test_status})"
done

exit $([ "${failed_test}" = "false" ])
