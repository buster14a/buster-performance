#!/bin/sh
# On the 9700X, from build.sh's folder: run.sh SQLITE3.C RESULTS SEED. One comparison in one hold of the lock, about 20 s.
set -e
src=$1; d=$2; seed=$3; mkdir -p "$d"
t=/dev/shm/vector-design.$$; mkdir "$t"; trap 'rm -r "$t"' EXIT
uname -srm > "$d/machine.txt"; grep -m1 "model name" /proc/cpuinfo >> "$d/machine.txt"; sha256sum bench-* alone wf-* > "$d/sha256.txt"
taskset -c 2 ./alone 25 > "$d/alone.txt"
for p in 0 16 32 48; do ./bench-$p check >> "$d/check.txt"; taskset -c 2 ./bench-$p 25 $((seed + p)) > "$d/bench-$p.txt"; done
# The compiler: shift 0 and 16 in turn, first one and then the other going first. Each run writes a file of its own.
: > "$d/wf.txt"
for p in 0 16 32 48; do
    for s in 0 16; do cp wf-$s-$p "$t/"; taskset -c 2 "$t/wf-$s-$p" -c "$src" -o "$t/warm.o"; rm "$t/warm.o"; done
    r=0
    while [ $r -lt 25 ]; do
        if [ $(((r + seed) % 2)) = 0 ]; then order="0 16"; else order="16 0"; fi
        for s in $order; do
            taskset -c 2 perf stat -x, -o "$t/stat" -e cycles:u,instructions:u,ls_misal_loads.ma64:u "$t/wf-$s-$p" -c "$src" -o "$t/$s.o"
            echo "$p $s $(grep -E ':u' "$t/stat" | cut -d, -f1 | tr '\n' ' ')" >> "$d/wf.txt"
        done
        cmp "$t/0.o" "$t/16.o"; rm "$t/0.o" "$t/16.o"; r=$((r + 1))
    done
done
echo complete >> "$d/check.txt"
