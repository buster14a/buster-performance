#!/usr/bin/env bash
R=/tmp/claude-1000/s/912583427239/scratchpad/radb
cd $R/raddebugger-tape-5b0d5f6/raddebugger/build
source ../../options.sh
for t in base head; do
  perf record -q -e instructions:u -c 20000 -o $R/perf-$t.data -- bash -c 'for i in 1 2 3 4 5 6 7 8 9 10; do taskset -c 1 "$@"; done' _ $R/bin-$t "${rad_flags[@]}" ../src/raddbg/raddbg_main.c -o $R/r-$t.o
  perf stat -x, -e instructions:u -- taskset -c 1 $R/bin-$t "${rad_flags[@]}" ../src/raddbg/raddbg_main.c -o $R/r-$t.o 2>&1 | cut -d, -f1 | sed "s/^/$t instr /"
done
cmp $R/r-base.o $R/r-head.o && echo same-object
