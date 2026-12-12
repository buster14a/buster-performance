#!/usr/bin/env bash
set -uo pipefail
BASE="$HOME/buster-fast-bench/wf-review-claude"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
SQL="$CORPUS/sqlite/sqlite3.c"
SHM=$(mktemp -d /dev/shm/claude-wfrev.XXXXXX)
trap 'rm -rf "$SHM"' EXIT
date -u +%FT%TZ; cat /proc/loadavg
for T in 4096 8192 49152; do
  rm -rf "$BASE/src-t$T"; cp -r "$BASE/src-20e433ba" "$BASE/src-t$T"
  sed -i "s/const uint32_t base_target = 24576u;/const uint32_t base_target = ${T}u;/" "$BASE/src-t$T/src/buster/compiler/c_wavefront.c"
  grep -c "base_target = ${T}u" "$BASE/src-t$T/src/buster/compiler/c_wavefront.c"
  ( cd "$BASE/src-t$T" && "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc tools/wavefront/wf_driver.c -lm -o "$BASE/bin/buster-wf-t$T" ) &
done
wait
ls -la "$BASE/bin/"
cp "$BASE/bin/buster-wf" "$BASE/bin/buster-wf-t24576"
for round in 1 2; do
for T in 24576 4096 8192 49152; do
  W="$BASE/bin/buster-wf-t$T"
  echo "== tile $T round $round"
  taskset -c 2 perf stat -e cycles:u,instructions:u,branch-misses:u,ic_cache_fill_l2:u,L1-dcache-load-misses:u,l2_cache_req_stat.ic_dc_miss_in_l2:u -- "$W" --bench-warm 20 "$SQL" "$SHM/w$T.o" -I"$CORPUS/sqlite" 2>&1 | grep -E "^\s+[0-9]|bench|breakdown"
  sha256sum "$SHM/w$T.o" | cut -c1-16
done
done
echo "== sqlite3.i"
"$CLANG" -E -P -I"$CORPUS/sqlite" "$SQL" -o "$SHM/sqlite3.i" 2>&1 | tail -3
ls -la "$SHM/sqlite3.i"
W="$BASE/bin/buster-wf"
taskset -c 2 "$W" --bench-warm 15 "$SHM/sqlite3.i" "$SHM/i.o" 2>&1 | tail -3
if [ ! -s "$SHM/i.o" ]; then
  "$CLANG" -E -P -undef -D__x86_64__ -D__GNUC__=4 -D__linux__ -D__STDC__=1 -D__STDC_VERSION__=201710L -D__STDC_HOSTED__=1 -D__LP64__ -D__CHAR_BIT__=8 -D__SIZE_TYPE__='unsigned long' -D__PTRDIFF_TYPE__=long -D__WCHAR_TYPE__=int -D__INT_MAX__=2147483647 -D__LONG_MAX__=9223372036854775807L -I"$CORPUS/sqlite" "$SQL" -o "$SHM/sqlite3.i" 2>&1 | tail -3
  ls -la "$SHM/sqlite3.i"
  taskset -c 2 "$W" --bench-warm 15 "$SHM/sqlite3.i" "$SHM/i.o" 2>&1 | tail -3
fi
taskset -c 2 perf stat -e cycles:u,instructions:u,branch-misses:u,ic_cache_fill_l2:u,L1-dcache-load-misses:u -- "$W" --bench-warm 15 "$SHM/sqlite3.i" "$SHM/i.o" 2>&1 | grep -E "^\s+[0-9]|bench|breakdown"
xz -1 -c "$SHM/sqlite3.i" > "$BASE/results/sqlite3.i.xz"; ls -la "$BASE/results/sqlite3.i.xz"
cat /proc/loadavg
echo M5_DONE
