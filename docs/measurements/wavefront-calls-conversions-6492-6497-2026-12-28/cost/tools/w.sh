#!/bin/bash
# w.sh ROUNDS DIR: samples of cycles over 4 file copies of each arm in DIR, on sqlite3.c and shell.c, folded by arm and address
cd "$(dirname "$0")"; N=$1; V=$2; I=${3:-$PWD/../claude-6712-sweep-98dd991209ad2ce7/wavefront-inputs/corpus/sqlite}
W=/dev/shm/claude-6712-w; mkdir $W || exit 1; A=($(ls $V)); for i in 0 1 2 3; do for a in "${A[@]}"; do cp $V/$a $W/$a-$i; mkdir $W/o$a-$i; done; done
cat > $W/loop.sh <<'IN'
W=/dev/shm/claude-6712-w; I=$1; u=$2; N=$3; shift 3; A=("$@"); n=${#A[@]}
for ((r = 0; r < N; r++)); do for i in 0 1 2 3; do for ((k = 0; k < n; k++)); do a=${A[$(( (k + r) % n ))]}-$i; $W/$a -w -c -I$I $I/$u.c -o $W/o$a/x.o; done; done; done
IN
for u in sqlite3 shell; do M=$N; [ $u = shell ] && M=$((N * 2))
 ${PERF:-taskset -c 3 perf record -q -e cycles -c 200003 -o $W/p.data --} bash $W/loop.sh $I $u $M "${A[@]}" 2>>$V.err
 [ -s $W/p.data ] && perf script -i $W/p.data -F comm,ip 2>/dev/null | awk '{sub(/-[0-9]+$/,"",$1); n[$1" "$2]++} END{for(k in n) print k, n[k]}' > $V.$u
done; rm -rf /dev/shm/claude-6712-w; echo ok > $V.done
