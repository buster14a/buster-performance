#!/bin/sh
# generate.sh CHAIN FUNCTIONS SHAPE: FUNCTIONS functions, each returning one chain of CHAIN operands.
# SHAPE: lit (a == K || ...), and (a != K && ...), rel (a < K || ...), var (a == b + K || ...), plain ((a >> K) || ...),
# call (g(a, K) || ...; prepend `int g(int, int);`), right (a == 0 || (a == 1 || (...))).
awk -v n="$1" -v m="$2" -v shape="$3" 'BEGIN {
    for (f = 0; f < m; f++) {
        printf "int f%d(int a, int b) {\n  return ", f
        if (shape == "right") {
            for (i = 0; i < n - 1; i++) printf "a == %d || (", i
            printf "a == %d", n - 1
            for (i = 0; i < n - 1; i++) printf ")"
        } else for (i = 0; i < n; i++) {
            if (i) printf (shape == "and" ? " && " : " || ")
            if (shape == "lit") printf "a == %d", i
            else if (shape == "and") printf "a != %d", i
            else if (shape == "var") printf "a == b + %d", i
            else if (shape == "plain") printf "(a >> %d)", i % 31
            else if (shape == "rel") printf "a < %d", i
            else if (shape == "call") printf "g(a, %d)", i
        }
        printf ";\n}\n"
    }
}'
