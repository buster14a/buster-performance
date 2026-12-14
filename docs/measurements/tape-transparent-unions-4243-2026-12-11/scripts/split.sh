#!/bin/bash
# split.sh COMPILER: each side of raw/split's calls by clang -O0 (c) and by COMPILER's tape path (b), linked in every
# combination with clang's main.o; every run must print the same value (raw/split/results.txt). Each b object must be
# the tape path's (.comment "buster tape") with no bail.
set -u
B=$(realpath "$1")
W=$(mktemp -d)
cp "$(dirname "$0")"/../raw/split/*.[ch] "$W"
cd "$W" || exit 1
clang -O0 -c main.c -o main.o
for side in callee caller; do
    clang -O0 -c $side.c -o c-$side.o
    BUSTER_TEST_TAPE_BAILS=b-$side.bail "$B" -c $side.c -o b-$side.o
    echo "$side by the tape path: $(readelf -p .comment b-$side.o | grep -c 'buster tape') object, bails: $(cut -f1 b-$side.bail 2>/dev/null | wc -l)"
done
for combo in "c c" "b c" "c b" "b b"; do
    set -- $combo
    clang main.o $1-caller.o $2-callee.o -o run-$1$2 && echo "caller=$1 callee=$2: $(./run-$1$2)"
done
rm -rf "$W"
