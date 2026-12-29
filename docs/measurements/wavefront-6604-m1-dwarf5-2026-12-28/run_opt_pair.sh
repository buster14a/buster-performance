#!/usr/bin/env bash
set -euo pipefail
CC="$PWD/gates-tmp/buster-cc"
SQL_DIR="/home/david/buster-fast-bench/agy-6604-m1/wavefront-inputs/corpus/sqlite"
SQL_C="$SQL_DIR/sqlite3.c"
SQL_BYTES="$(stat -c %s "$SQL_C")"
OUT_P="/tmp/m1_pair_plain.o"
OUT_G="/tmp/m1_pair_g1.o"
OUT_C="/tmp/m1_pair_ctrl.o"

# Warm/create outputs for existing mode
"$CC" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$SQL_DIR" "$SQL_C" -o "$OUT_P"
"$CC" -g1 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$SQL_DIR" "$SQL_C" -o "$OUT_G"
"$CC" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$SQL_DIR" "$SQL_C" -o "$OUT_C"

echo "=== Zen 5 -g1 sqlite3.o SHA-256 & size ==="
sha256sum "$OUT_G"
ls -l "$OUT_P" "$OUT_G"
readelf -SW "$OUT_G" | grep -E "Name|debug|text|rela\.debug"

echo "=== 1. Paired sqlite3.c --out-state existing ==="
./build/wf_bench --pair --reps 15 --copies 8 --out-state existing --core-cycles --bytes "$SQL_BYTES" \
  --raw pair-m1/sqlite3_g1_existing.raw \
  -- plain "$CC" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$SQL_DIR" "$SQL_C" -o "$OUT_P" \
  ::: g1   "$CC" -g1 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$SQL_DIR" "$SQL_C" -o "$OUT_G" \
  ::: ctrl "$CC" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$SQL_DIR" "$SQL_C" -o "$OUT_C" \
  | tee pair-m1/sqlite3_g1_existing.txt | tail -n 35

echo "=== 2. Paired sqlite3.c --out-state new ==="
rm -f "$OUT_P" "$OUT_G" "$OUT_C"
./build/wf_bench --pair --reps 15 --copies 8 --out-state new --core-cycles --bytes "$SQL_BYTES" \
  --raw pair-m1/sqlite3_g1_new.raw \
  -- plain "$CC" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$SQL_DIR" "$SQL_C" -o "$OUT_P" \
  ::: g1   "$CC" -g1 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$SQL_DIR" "$SQL_C" -o "$OUT_G" \
  ::: ctrl "$CC" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$SQL_DIR" "$SQL_C" -o "$OUT_C" \
  | tee pair-m1/sqlite3_g1_new.txt | tail -n 35

echo "=== 3. perf stat -r 10 plain vs -g1 (existing) ==="
"$CC" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$SQL_DIR" "$SQL_C" -o "$OUT_P"
"$CC" -g1 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$SQL_DIR" "$SQL_C" -o "$OUT_G"
{
  echo "--- PLAIN ---"
  taskset -c 2 perf stat -r 10 -e cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults,L1-icache-load-misses \
    "$CC" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$SQL_DIR" "$SQL_C" -o "$OUT_P" 2>&1
  echo "--- -g1 ---"
  taskset -c 2 perf stat -r 10 -e cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults,L1-icache-load-misses \
    "$CC" -g1 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$SQL_DIR" "$SQL_C" -o "$OUT_G" 2>&1
} | tee pair-m1/perf_stat.txt
rm -f "$OUT_P" "$OUT_G" "$OUT_C"
