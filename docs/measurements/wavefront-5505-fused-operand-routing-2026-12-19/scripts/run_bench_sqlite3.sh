#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/5505-agy"
BIN="$WORK/bin"
RAW="$WORK/raw/part2/sqlite3"
mkdir -p "$RAW"
rm -f "$RAW/lbr_throttle.txt"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
TMP="/dev/shm/c5505_b_sq_$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

for P in 0 1040 2096; do
  "$BIN/wf_bench" --pair --cpu 2 --reps 21 --repeat 2 --raw "$RAW/pair_p${P}.tsv" -- \
    stock "$BIN/buster-wf-cc-stock-p${P}" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq_stock.o" \
    ::: pA "$BIN/buster-wf-cc-pA-p${P}" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq_pA.o" \
    ::: pB "$BIN/buster-wf-cc-pB-p${P}" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq_pB.o" \
    ::: pC "$BIN/buster-wf-cc-pC-p${P}" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq_pC.o" \
    > "$RAW/pair_p${P}.txt" 2>&1
done

for arm in stock pA pB pC; do
  exe="$BIN/buster-wf-cc-${arm}-p0"
  out="$TMP/sq_perf_${arm}.o"
  taskset -c 2 "$exe" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$out"
  taskset -c 2 perf stat -j -r 9 -e cycles:u,cycles:k,instructions:u,branch-misses:u,minor-faults \
    -o "$RAW/perfA_${arm}.json" -- "$exe" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$out"
  taskset -c 2 perf stat -j -r 9 -e L1-icache-load-misses:u,op_cache_hit_miss.op_cache_miss:u,L1-dcache-load-misses:u,r1000001a0:u \
    -o "$RAW/perfB_${arm}.json" -- "$exe" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$out"
done

for arm in stock pA pB pC; do
  exe="$BIN/buster-wf-cc-${arm}-p0-g"
  out="$TMP/sq_lbr_${arm}.o"
  taskset -c 2 perf record -j any,u -e branch-misses:u -c 2000 -o "$RAW/lbr_${arm}.data" -- \
    bash -c "for i in 1 2 3 4 5; do $exe -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION $CORP/sqlite/sqlite3.c -o $out; done" \
    2> "$RAW/lbr_${arm}.stderr"
  perf report -i "$RAW/lbr_${arm}.data" --stdio --no-children --sort=symbol --percent-limit=0.5 > "$RAW/lbr_sym_${arm}.txt" 2>/dev/null || true
  thr=$(perf report -D -i "$RAW/lbr_${arm}.data" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
  echo "LBR_THROTTLE_${arm}=$thr" >> "$RAW/lbr_throttle.txt"
done

echo "BENCH_SQLITE3_OK"
