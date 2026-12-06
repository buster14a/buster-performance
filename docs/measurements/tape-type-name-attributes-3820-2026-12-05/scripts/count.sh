#!/bin/bash
# count.sh A B ROUNDS: user instructions of `-c sqlite3.c` and of RAD's five units by A's and B's compilers on CPU 2,
# alternating, ROUNDS rounds; a line each: tree unit instructions.
set -uo pipefail
. "$(dirname "$0")/common.sh"
D=$W/objects
snapshot before
for r in $(seq 1 $3); do
    for t in $1 $2; do
        C=$W/$t/build/compiler
        n=$(perf stat -x, -e instructions:u taskset -c 2 $C -c $SQLFLAGS $SQLITE/sqlite3.c -o $D/count.o 2>&1 >/dev/null | grep instructions | cut -d, -f1)
        echo "$t sqlite3 $n"
        for u in metagen raddbg_server radbin radlink raddbg; do
            n=$(perf stat -x, -e instructions:u taskset -c 2 $RAD/compile.sh $C $u $D/count.o 2>&1 >/dev/null | grep instructions | cut -d, -f1)
            echo "$t $u $n"
        done
    done
done
snapshot after
