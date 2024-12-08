from test import Test, Result, EXIT_SUCCESS, EXIT_FAILURE, NO_ERRORS, START_ERROR, RUNTIME_ERROR, FILE_WRITTEN
import pathlib


executable = './reversi'
utils_dir = pathlib.Path('.')
PRINT_ALL = False

default_board_contents = (
        'X\n'
        '________\n'
        '________\n'
        '________\n'
        '___OX___\n'
        '___XO___\n'
        '________\n'
        '________\n'
        '________'
        )


option_parser_tests = [
    Test(executable, stdin='Q\n\n'),
    Test(executable, stdin='Q\n\n', args=['-x'], expected_result=START_ERROR),
    ] + [
        Test(executable, stdin='Q\n\n', args=args.split(' '))
        for args in [
            '-v', '--verbose',
            '-V', '--version',
            '-h', '--help', '--he',
            '-b', '--black-ai', '-b0', '--black-ai=0', '-b1', '--black-ai=1',
            '-w', '--white-ai', '-w0', '--white-ai=0', '-w1', '--white-ai=1',
            '-s 2 -b -w', '--size 2 --black-ai --white-ai',
            '-b0 -w1', '--black-ai=0 --white-ai=1',
            '-s 1', '--size 1',
            '-s 2', '--size 2',
            '-s 3', '--size 3',
            '-s 4', '--size 4',
            '-s 5', '--size 5',
            '-b0 -s 1', '--black-ai=0 --size 1',
            '-w0 -s 1', '--white-ai=0 --size 1',
            ]
    ] + [
        Test(executable, stdin='Q\n\n', args=args.split(' '), expected_result=START_ERROR)
        for args in [
            '-b10', '--black-ai=10',
            '-w10', '--white-ai=10',
            '-s', '--size',
            '-s 0', '--size 0',
            '-s 6', '--size 6',
            ]
    ]

argument_parser_tests = [
    Test(executable, stdin='Q\n\n', args=['board.txt'], using_files={'board.txt'}),
    Test(executable, stdin='Q\n\n', args=['-v', 'board.txt'], using_files={'board.txt'}),
    Test(executable, stdin='Q\n\n', args=['--verbose', 'board.txt'], using_files={'board.txt'}),
    Test(executable, stdin='Q\n\n', args=['-c'], timeout=6),
    Test(executable, stdin='Q\n\n', args=['--contest'], timeout=6),
    Test(executable, stdin='Q\n\n', args=['-c', 'missing.txt'], expected_result=START_ERROR, timeout=6),
    Test(executable, stdin='Q\n\n', args=['--contest', 'missing.txt'], expected_result=START_ERROR, timeout=6),
    Test(executable, stdin='Q\n\n', args=['-c', '/etc/shadow'], expected_result=START_ERROR, timeout=6),
    Test(executable, stdin='Q\n\n', args=['--contest', '/etc/shadow'], expected_result=START_ERROR, timeout=6),
    Test(executable, stdin='Q\n\n', args=['-c', 'board.txt'], using_files={'board.txt'}, timeout=6),
    Test(executable, stdin='Q\n\n', args=['--contest', 'board.txt'], using_files={'board.txt'}, timeout=6),
    Test(executable, stdin='Q\n\n', args=['-c', '-v', 'board.txt'], using_files={'board.txt'}, timeout=6),
    Test(executable, stdin='Q\n\n', args=['--contest', '--verbose', 'board.txt'], using_files={'board.txt'}, timeout=6),
    ]

board_parser_tests = [
        Test(executable, stdin='Q\n\n', expected_result=NO_ERRORS, args=[filepath.relative_to(utils_dir).as_posix()], using_files={filepath.relative_to(utils_dir).as_posix()})
        for filepath in utils_dir.glob('board_parser/*.pass')
    ] + [
        Test(executable, stdin='Q\n\n', expected_result=START_ERROR, args=[filepath.relative_to(utils_dir).as_posix()], using_files={filepath.relative_to(utils_dir).as_posix()})
        for filepath in utils_dir.glob('board_parser/*.fail')
    ]

program_user_interface_tests = [
    Test(executable, stdin='q\n\n'),
    Test(executable, stdin='Q\n\n'),
    Test(executable, stdin='q\ny\n\n', expected_result=FILE_WRITTEN('board.txt')),
    Test(executable, stdin='q\ny\nmy_board.txt\n', expected_result=FILE_WRITTEN('my_board.txt')),
    Test(executable, stdin='q\nY\n\n', expected_result=FILE_WRITTEN('board.txt')),
    Test(executable, stdin='q\nY\n\n', args=['-s', '1']),
    Test(executable, stdin='q\nY\n\n', args=['-s', '2'],
         expected_result=FILE_WRITTEN('board.txt',
                                      'X\n'
                                      '____\n'
                                      '_OX_\n'
                                      '_XO_\n'
                                      '____')),
    Test(executable, stdin='q\nY\n\n', args=['-s', '3'],
         expected_result=FILE_WRITTEN('board.txt',
                                      'X\n'
                                      '______\n'
                                      '______\n'
                                      '__OX__\n'
                                      '__XO__\n'
                                      '______\n'
                                      '______')),
    Test(executable, stdin='q\nY\n\n', args=['-s', '4'],
         expected_result=FILE_WRITTEN('board.txt',
                                      'X\n'
                                      '________\n'
                                      '________\n'
                                      '________\n'
                                      '___OX___\n'
                                      '___XO___\n'
                                      '________\n'
                                      '________\n'
                                      '________')),
    Test(executable, stdin='q\nY\n\n', args=['-s', '5'],
         expected_result=FILE_WRITTEN('board.txt',
                                      'X\n'
                                      '__________\n'
                                      '__________\n'
                                      '__________\n'
                                      '__________\n'
                                      '____OX____\n'
                                      '____XO____\n'
                                      '__________\n'
                                      '__________\n'
                                      '__________\n'
                                      '__________')),
    Test(executable, stdin='Q\n\n', args=['board-move_on_10th_row.input'], using_files={'board-move_on_10th_row.input'}),
    Test(executable, stdin='d0\nq\ny\naaaa\n', expected_result=FILE_WRITTEN('aaaa', default_board_contents)),
    ] + [
        Test(executable, stdin=input_moves+'\nq\ny\n\n', expected_result=FILE_WRITTEN('board.txt', default_board_contents))
        for input_moves in [
            'd0', 'aaaaaaaaaaaaaaaaaaaaa', '0d', '00',
            ' 0    0  ', '   d    2\ne   2   ',
            ' '*(80*16)+'d2', 'a'*(80*22+10),
        ]
    ] + [
    Test(executable,
         stdin='c4\nq\ny\n\n',
         expected_result=FILE_WRITTEN('board.txt',
                                      'O\n'
                                      '________\n'
                                      '________\n'
                                      '________\n'
                                      '__XXX___\n'
                                      '___XO___\n'
                                      '________\n'
                                      '________\n'
                                      '________')),
    Test(executable,
         stdin='c4\nc3\nd3\nc5\nb3\ne3\nf3\na2\nf5\ng3\ne2\ne1\nb5\na6\na5\na4\nd2\ng5\nf1\nd1\nc1\nq\ny\n\n',
         expected_result=FILE_WRITTEN('board.txt',
                                      'X\n'
                                      '__XXXX__\n'
                                      'O__OO___\n'
                                      '_OOOOOO_\n'
                                      'O_OOO___\n'
                                      'OOOOOOO_\n'
                                      'O_______\n'
                                      '________\n'
                                      '________')),
    ]

eof_tests = [
    Test(executable, args=[], stdin='q'),
    Test(executable, args=[], stdin='q\n'),
    Test(executable, args=[], stdin='q\nn'),
    Test(executable, args=[], stdin='q\nyn'),
    Test(executable, args=[], stdin='q\nx'),
    Test(executable, args=[], stdin='q\ny', expected_result=FILE_WRITTEN('board.txt')),
    Test(executable, args=[], stdin='q\ny\n', expected_result=FILE_WRITTEN('board.txt')),
    Test(executable, args=[], stdin='q\ny\nname', expected_result=FILE_WRITTEN('name')),
]

case_tests = [
    Test(executable, args=[], stdin='q\n\n'),
    Test(executable, args=[], stdin='Q\n\n'),
    Test(executable, args=[], stdin='q\nn\n'),
    Test(executable, args=[], stdin='Q\nn\n'),
    Test(executable, args=[], stdin='q\nN\n'),
    Test(executable, args=[], stdin='Q\nN\n'),
    Test(executable, args=[], stdin='q\nyn\n'),
    Test(executable, args=[], stdin='Q\nyn\n'),
    Test(executable, args=[], stdin='q\nYn\n'),
    Test(executable, args=[], stdin='Q\nYn\n'),
    Test(executable, args=[], stdin='q\nyN\n'),
    Test(executable, args=[], stdin='Q\nyN\n'),
    Test(executable, args=[], stdin='q\nYN\n'),
    Test(executable, args=[], stdin='Q\nYN\n'),
    Test(executable, args=[], stdin='q\nx\n'),
    Test(executable, args=[], stdin='Q\nx\n'),
    Test(executable, args=[], stdin='q\nX\n'),
    Test(executable, args=[], stdin='Q\nX\n'),
    Test(executable, args=[], stdin='q\ny\n\n', expected_result=FILE_WRITTEN('board.txt')),
    Test(executable, args=[], stdin='Q\ny\n\n', expected_result=FILE_WRITTEN('board.txt')),
    Test(executable, args=[], stdin='q\nY\n\n', expected_result=FILE_WRITTEN('board.txt')),
    Test(executable, args=[], stdin='Q\nY\n\n', expected_result=FILE_WRITTEN('board.txt')),
    Test(executable, args=[], stdin='q\ny\nname\n', expected_result=FILE_WRITTEN('name')),
    Test(executable, args=[], stdin='Q\ny\nname\n', expected_result=FILE_WRITTEN('name')),
    Test(executable, args=[], stdin='q\nY\nname\n', expected_result=FILE_WRITTEN('name')),
    Test(executable, args=[], stdin='Q\nY\nname\n', expected_result=FILE_WRITTEN('name')),
]

valgrind_tests = [
        Test('valgrind', executable_is_absolute=True,
             args=args.split(' '), using_files=files,
             expected_result=Result(EXIT_SUCCESS, True, True), timeout=60)
        for args, files in [
            ('./reversi -h', {'reversi'}),
            ('./reversi --help', {'reversi'}),
            ('./reversi -V', {'reversi'}),
            ('./reversi --version', {'reversi'}),
            ('./reversi board_parser/board-with_comments.pass', {'reversi', 'board_parser/board-with_comments.pass'}),
            ('./board_tests', {'board_tests'}),
            ('./reversi -c', {'reversi'}),
            ('./reversi -c board_parser/board-with_comments.pass', {'reversi', 'board_parser/board-with_comments.pass'}),
            ]
    ]

timeout_tests = [
        Test(executable, args=['-c', '-t', str(time)], timeout=time+1)
        for time in range(2, 10)
    ]


tests = sum([
    option_parser_tests,
    argument_parser_tests,
    board_parser_tests,
    program_user_interface_tests,
    eof_tests,
    valgrind_tests,
    case_tests,
    timeout_tests,
    ], start=[])


import threading
threads = [threading.Thread(target=test.test) for test in tests]
for thread in threads:
    thread.start()
for thread, test in zip(threads, tests):
    thread.join()
    if not test.passed or PRINT_ALL:
        test.print()
        print()


test_count = len(tests)
pass_count = sum(test.passed == True for test in tests)
fail_count = test_count - pass_count
print(f'Passed: {pass_count}; Failed: {fail_count}')
