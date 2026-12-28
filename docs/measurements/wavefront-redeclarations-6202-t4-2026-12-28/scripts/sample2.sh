#!/bin/bash
# sample2.sh ROUNDS ARM...: samples of cycles, then of instructions, over 4 file copies of each arm's program on sqlite3.c, folded by arm and address.
set -e
cd "$(dirname "$0")"; N=$1; shift
I=~/buster-fast-bench/claude-6202-t4-sweep-90f2c013c911bc4c/wavefront-inputs/corpus/sqlite
W=/dev/shm/claude-6202-prof; rm -rf $W; mkdir -p $W; rm -f counts.*
for i in 0 1 2 3; do for a in "$@"; do cp $a $W/$a-$i; mkdir $W/o$a-$i; done; done
cat > $W/loop.sh <<'IN'
W=/dev/shm/claude-6202-prof; I=$1; N=$2; shift 2; A=("$@"); n=${#A[@]}
for ((r = 0; r < N; r++)); do for i in 0 1 2 3; do for ((k = 0; k < n; k++)); do a=${A[$(( (k + r) % n ))]}-$i; $W/$a -w -c $I/sqlite3.c -o $W/o$a/x.o; done; done; done
IN
for e in cycles instructions:u; do
 taskset -c 3 perf record -q -e $e -c 200003 -o $W/p.data -- bash $W/loop.sh $I $N "$@" 2>>rec.err
 perf script -i $W/p.data -F comm,ip 2>/dev/null | awk '{sub(/-[0-9]+$/,"",$1); n[$1" "$2]++} END{for(k in n) print k, n[k]}' > counts.${e%%:*}
done
rm -rf $W; echo ok > done
