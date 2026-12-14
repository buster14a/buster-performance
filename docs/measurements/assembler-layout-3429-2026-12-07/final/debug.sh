#!/bin/bash
# debug.sh ORDER: sqlite3 by gcc -O2 -g, a whole `assemble` by the compilers in ORDER.
for c in $1; do
    echo "$c $(taskset -c 2 ./compiler-$c assemble --timing -o rz/timing-$c.o inputs/sqlite3-gcc-g.s 2>&1 | grep -o 'rounds=[0-9]*\|[a-z_]*_ns=[0-9]*' | tr '\n' ' ')" >> rz/debug.txt
done
