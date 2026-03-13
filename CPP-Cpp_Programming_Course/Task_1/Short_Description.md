# Introduction
The C++ Standard Library provides implementations of many data structures, such as pair, tuple, array, vector, string, string_view, unordered_set, set, unordered_map, map, queue, etc., as well as implementations of basic algorithms, such as sort, lower_bound, upper_bound, max_element, etc. The goal of the first assignment is to practice using this library. Students should:
- learn the basics of using STL,
- become aware of the need to verify the correctness of input data,
- learn how to make programming decisions,
- and reinforce the importance of program testing.

Mastermind is a famous game invented by Mordecai Meirowitz in 1970. It's a two-player game. The codemaker establishes a secret consisting of n pieces, each in one of k colors. The codebreaker attempts to discover the secret by asking whether the sequence of pieces he provides matches the secret. The choosing player's answer consists of b black pieces and w white pieces. The number of black pieces is the number of positions occupied by pieces of the same color in the question and secret. The number of white pieces is the number of pieces whose color matches but are in the wrong position. The game ends when the choosing player answers b = n, w = 0.

# Instructions
Write a program for an interactive game of Mastermind.