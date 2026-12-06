#!/bin/bash
# cprof.sh COMPILES CONFIG...: where a configuration's compile of sqlite3.c spends its instructions. One lock hold a
# configuration: COMPILES compiles through the runner on CPU 2 under perf record (instructions:u every 400,009, under
# the 9700X's 63,300 samples a second), then each function's samples into results/cprof/CONFIG.txt.
set -uo pipefail
. "$(dirname "$0")/common.sh"
compiles=$1
shift
out=$W/results/cprof
mkdir -p $out $W/lists
for c in "$@"; do
    cc=$TREES/$(config_tree $c)/build/compiler
    for i in $(seq 1 $compiles); do echo "$cc $sqlite_flags -c $SQLITE/sqlite3.c -o sqlite3.o"; done > $W/lists/cprof.$c
    o=$W/cobj/cprof/$c
    rm -rf "${o:?}"
    mkdir -p $o
    $LOCK timeout -k 15 900 perf record -q -e instructions:u -c 400009 -o $out/$c.data -- taskset -c 2 $RUNLIST -C $o -s $out/$c.status $W/lists/cprof.$c > $out/$c.wall 2> $out/$c.stderr
    rm -rf "${o:?}"
    perf report -i $out/$c.data --stdio --sort symbol -n --percent-limit 0.05 2> /dev/null | grep -v '^#' | grep -v '^$' > $out/$c.txt
    echo "== $c $(head -3 $out/$c.txt)"
done
echo done
