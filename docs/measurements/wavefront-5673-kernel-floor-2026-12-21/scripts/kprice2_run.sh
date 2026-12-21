#!/usr/bin/env bash
# More unit prices on CPU 2, and the cost of the thpoff wrapper itself (run under the lock).
set -euo pipefail
W=$HOME/buster-fast-bench/5673-claude
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
mkdir -p "$W/res/kprice" "$W/res/spawn"
cat "$CORP/sqlite/sqlite3.c" "$CORP/libc/musl/include/stdio.h" > /dev/null
for i in 1 2 3; do taskset -c 2 "$W/bin/kprice2" "$CORP/libc/musl/include/stdio.h" "$CORP/sqlite/sqlite3.c" > "$W/res/kprice/more$i.tsv"; done
EV=cycles:u,cycles:k,instructions:u,instructions:k,page-faults
taskset -c 2 perf stat -x, -r 1000 -e $EV -o "$W/res/spawn/thpoff_exit0_child.csv" -- "$W/bin/thpoff" "$W/bin/exit0"
taskset -c 2 perf stat -x, -r 1000 -e $EV -o "$W/res/spawn/exit0_child_again.csv" -- "$W/bin/exit0"
cat "$W/res/kprice/more1.tsv" "$W/res/spawn/thpoff_exit0_child.csv" "$W/res/spawn/exit0_child_again.csv"
