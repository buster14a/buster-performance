#!/bin/bash
# gate.sh OUT ROUNDS VARIANT...: benchmark-debug at each rows-per-function count and shape (compiler-VARIANT), and
# -c -g of sqlite3.c by both tiers under perf stat, the variants' order turning each round. Run under the lock, on CPU 2.
set -uo pipefail
cd ~/buster-fast-bench/3454-debug-claude-fable || exit 1
D=$PWD
out=$D/$1; rounds=$2; shift 2
variants=("$@")
mkdir -p "$out"
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$corpus/sqlite
S=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$sqlite" "$sqlite/sqlite3.c")
work=/dev/shm/claude-fable-3454
rm -rf "$work"; mkdir -p "$work"
declare -A shapes=([plain]="" [body]="--body" [body-long4]="--body --long 4" [body-long6]="--body --long 6" [body-long6-other]="--body --long 6 --other-file 100")
n=${#variants[@]}
date -u +%FT%TZ > "$out/start"
for ((r = 0; r < rounds; r++)); do
    for ((k = 0; k < n; k++)); do
        v=${variants[$(((k + r) % n))]}
        for shape in plain body body-long4 body-long6 body-long6-other; do
            : > "$out/debug-$v-$shape-$r.txt"
            for rows in 1 2 3 4 5 6 7 8 9 10 11 12 13 15 16 17 31 32 33 63 64 65 127 128 129 256 1024; do
                functions=$((65536 / rows))
                echo "rows $rows" >> "$out/debug-$v-$shape-$r.txt"
                taskset -c 2 "$D/compiler-$v" benchmark-debug --functions $functions --rows $rows ${shapes[$shape]} >> "$out/debug-$v-$shape-$r.txt" 2>&1; echo "$v $shape $rows $r: $?" >> "$out/status.txt"
            done
        done
        for mode in tier0 tier1; do
            [ "$mode" = tier1 ] && opt=(--tier1) || opt=()
            (cd "$work" && perf stat -x, -e cycles:u,instructions:u -o "$out/compile-$v-$mode-$r.csv" taskset -c 2 "$D/compiler-$v" -c -g "${opt[@]}" --lanes 1 "${S[@]}" -o sqlite3.o > /dev/null 2>> "$out/stderr.txt"); echo "$v compile $mode $r: $?" >> "$out/status.txt"
            sha256sum "$work/sqlite3.o" | cut -d' ' -f1 > "$out/object-$v-$mode-$r.sha256"
        done
    done
done
rm -rf "$work"
date -u +%FT%TZ > "$out/end"
echo done > "$out/done"
