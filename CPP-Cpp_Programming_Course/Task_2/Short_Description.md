# Introduction
The C++ Standard Library provides very useful containers not found in the C library. C++ allows you to define complex data structures, such as
- unordered_map<long, map<string, pair<array<bitset<N>, N>, array<bitset<N>, N>>>>

We often need to combine C code with C++ code.

The goal of this assignment is to write a C++ module that handles named partially ordered collections (posets) for use in C. The module consists of a header file (with the .h extension) and an implementation file (with the .cpp extension).

When solving this problem, students should learn:
- additional containers from the STL,
- how to combine C++ code with C code,
- methods for initializing global objects in C++ and the resulting problems,
namespaces, the preprocessor, and elements of conditional compilation.

# Command
A partially ordered set is a pair consisting of a set and a binary reflexive, antisymmetric, and transitive relation on that set. The named_poset_collections module handles partially ordered sets on a set whose elements are integers from 0 to N - 1, where N is a positive constant set during module compilation. Its default value is 32 and can be changed with the -D compiler parameter. Partially ordered sets have names. The name is a non-empty string consisting of lowercase and uppercase English letters, digits, and the underscore character. Partially ordered sets within a collection are ordered lexicographically by their names. This lexicographic order is induced by the order on the ASCII values ​​of the characters.