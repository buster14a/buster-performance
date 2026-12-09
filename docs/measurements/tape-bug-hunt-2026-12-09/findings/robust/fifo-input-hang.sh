#!/bin/sh
# HANG: a named FIFO as the input. tape: blocks forever in open(); --no-tape and clang: exit 0.
B=${B:-/home/user/buster/build/tapehunt/compiler-release}
d=$(mktemp -d); mkfifo $d/t.c
(printf 'int x;\n' > $d/t.c &); timeout 5 $B -c --no-tape $d/t.c -o $d/n.o; echo "--no-tape rc=$?"
(printf 'int x;\n' > $d/t.c &); timeout 5 $B -c $d/t.c -o $d/t.o; echo "tape rc=$? (124 = timed out)"
rm -rf $d
