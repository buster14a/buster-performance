#!/bin/bash
# early.sh CPU OUT: samples today's compiler, in fresh processes, by function with call chains: cycles, and instructions and mispredictions
here=$(cd "$(dirname "$0")" && pwd); . $here/root/args.sh; cpu=$1; out=$2; mkdir -p $out
one() { # corpus runs event period name [graph]
  args_for $1 $out/x.o; echo "$1 $2 $4" > $out/$1.$5.runs
  perf record -q ${6:+--call-graph} ${6:+dwarf,$6} -e $3 -c $4 -o $out/$1.$5.data -- taskset -c $cpu bash -c 'n=$1; shift; for ((i=0;i<n;i++)); do "$@"; done' _ $2 $here/root/cc "${ARGS[@]}" 2> $out/$1.$5.err
}
S=${S:-1}
case ${3:-all} in
slow) one raddbg $((300/S)) cycles:u 1000003 slow 4096;;
slow2) one sqlite3 $((1200/S)) cycles:u 1000003 slow 4096;;
stat) args_for raddbg $out/x.o; perf stat -r 20 -e cycles:u,cycles:k,instructions:u,ex_ret_brn_misp:u taskset -c $cpu $here/root/cc "${ARGS[@]}" 2> $out/raddbg.stat; args_for sqlite3 $out/x.o; perf stat -r 50 -e cycles:u,cycles:k,instructions:u,ex_ret_brn_misp:u taskset -c $cpu $here/root/cc "${ARGS[@]}" 2> $out/sqlite3.stat;;
cyc) one raddbg $((40/S)) cycles:u 100003 cyc 4096; one sqlite3 $((100/S)) cycles:u 100003 cyc 4096;;
flat) one raddbg $((40/S)) cycles:u 100003 flat; one sqlite3 $((150/S)) cycles:u 50021 flat;;
rest) one raddbg $((10/S)) instructions:u 100003 ins 4096; one sqlite3 $((30/S)) instructions:u 100003 ins 4096; one raddbg $((20/S)) ex_ret_brn_misp:u 1009 mis 4096; one sqlite3 $((40/S)) ex_ret_brn_misp:u 503 mis 4096;;
esac
