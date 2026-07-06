# Reversi

In the context of my studies, I was asked to code a terminal version of the game of reversi in C.
The goals were code correctness, code quality, and speed.

The program runs a game between two players, the two players being either:
- random: chooses a random move from the possible set,
- human: prompts the user for a move,
- computer: uses a minimax-style algorithm to choose a move.

Most of the work in the final weeks of the project involved improving the speed at which the minimax tactic finds an optimal or close to optimal move, to ensure the best performance under timeout constraints.
The improvements on top of minimax alpha-beta pruning are described in the report.
The algorithmns of everyone in the class then faced eachother in many games, and I'm proud to say my minimax tactic got the second best score.
