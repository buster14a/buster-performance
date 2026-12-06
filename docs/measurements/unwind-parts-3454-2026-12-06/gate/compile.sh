#!/bin/bash
# compile.sh OUT ROUNDS VARIANT...: the backend chain with CFI (benchmark-unwind's vector and published ways, 256 and
# 4096 functions) and -c -g of sqlite3.c by both tiers under perf stat, by compiler-VARIANT, the variants' order turning
# each round. Run under the lock, on CPU 2.
set -uo pipefail
cd ~/buster-fast-bench/3454-unwind-claude-fable || exit 1
D=$PWD
out=$D/$1; rounds=$2; shift 2
variants=("$@")
mkdir -p "$out"
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$corpus/sqlite
S=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$sqlite" "$sqlite/sqlite3.c")
work=/dev/shm/claude-fable-3454
rm -rf "$work"; mkdir -p "$work"
n=${#variants[@]}
date -u +%FT%TZ > "$out/start"
for ((r = 0; r < rounds; r++)); do
    for ((k = 0; k < n; k++)); do
        v=${variants[$(((k + r) % n))]}
        for f in 256 4096; do
            for way in vector published; do
                taskset -c 2 "$D/compiler-$v" benchmark-unwind --functions $f --only $way > "$out/chain-$v-$way-$f-$r.txt" 2>&1; echo "$v chain $way $f $r: $?" >> "$out/status.txt"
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
