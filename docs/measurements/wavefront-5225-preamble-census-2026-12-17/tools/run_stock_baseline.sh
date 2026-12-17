#!/usr/bin/env bash
set -euo pipefail
BASE="/home/david/buster-fast-bench/census-5225-preamble"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
BIN="$BASE/build/stock-buster-wf-cc"
RUN="$BASE/tools/run_locked.sh"
LOG="$BASE/out/hygiene_stock.log"
SHM="/dev/shm/census-5225-stock"

MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
  "-I$CORP/libc/musl/arch/x86_64"
  "-I$CORP/libc/musl/arch/generic"
  "-I$CORP/musl-generated/obj/src/internal"
  "-I$CORP/libc/musl/src/include"
  "-I$CORP/libc/musl/src/internal"
  "-I$CORP/musl-generated/obj/include"
  "-I$CORP/libc/musl/include"
  -c)
LUA_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
CTEST_FLAGS=(-w -c)

mapfile -t MUSL_FILES < "$BASE/corpora/musl1336.list"
mapfile -t LUA_FILES  < "$BASE/corpora/lua33.list"
mapfile -t CTEST_FILES < "$BASE/corpora/ctest220.list"

rm -rf "$SHM"
mkdir -p "$SHM/musl" "$SHM/lua" "$SHM/ctest" "$SHM/musl_nopool" "$SHM/lua_nopool" "$SHM/ctest_nopool"

# 1. Stock pooled runs -> reference .o SHA256 + --preamble-stats + --preamble-trace
$RUN stock-musl-ref "$LOG" bash -c "cd '$SHM/musl' && taskset -c 2 '$BIN' --preamble-stats --preamble-trace ${MUSL_FLAGS[*]} \$(cat '$BASE/corpora/musl1336.list') 2> '$BASE/out/stock_musl_trace.txt'"
$RUN stock-lua-ref "$LOG" bash -c "cd '$SHM/lua' && taskset -c 2 '$BIN' --preamble-stats --preamble-trace ${LUA_FLAGS[*]} \$(cat '$BASE/corpora/lua33.list') 2> '$BASE/out/stock_lua_trace.txt'"
$RUN stock-ctest-ref "$LOG" bash -c "cd '$SHM/ctest' && taskset -c 2 '$BIN' --preamble-stats --preamble-trace ${CTEST_FLAGS[*]} \$(cat '$BASE/corpora/ctest220.list') 2> '$BASE/out/stock_ctest_trace.txt'"

(cd "$SHM/musl"  && LC_ALL=C ls *.o | sort | xargs sha256sum) > "$BASE/out/stock_sha256_musl.txt"
(cd "$SHM/lua"   && LC_ALL=C ls *.o | sort | xargs sha256sum) > "$BASE/out/stock_sha256_lua.txt"
(cd "$SHM/ctest" && LC_ALL=C ls *.o | sort | xargs sha256sum) > "$BASE/out/stock_sha256_ctest.txt"

echo "=== SHA256 COUNTS ==="
wc -l "$BASE/out/stock_sha256_musl.txt" "$BASE/out/stock_sha256_lua.txt" "$BASE/out/stock_sha256_ctest.txt"

# 2. Stock --no-preamble-pool byte-identity verify vs pooled
$RUN stock-musl-nopool-verify "$LOG" bash -c "cd '$SHM/musl_nopool' && taskset -c 2 '$BIN' --no-preamble-pool ${MUSL_FLAGS[*]} \$(cat '$BASE/corpora/musl1336.list')"
$RUN stock-lua-nopool-verify "$LOG" bash -c "cd '$SHM/lua_nopool' && taskset -c 2 '$BIN' --no-preamble-pool ${LUA_FLAGS[*]} \$(cat '$BASE/corpora/lua33.list')"
$RUN stock-ctest-nopool-verify "$LOG" bash -c "cd '$SHM/ctest_nopool' && taskset -c 2 '$BIN' --no-preamble-pool ${CTEST_FLAGS[*]} \$(cat '$BASE/corpora/ctest220.list')"

(cd "$SHM/musl_nopool"  && sha256sum -c --quiet "$BASE/out/stock_sha256_musl.txt")
(cd "$SHM/lua_nopool"   && sha256sum -c --quiet "$BASE/out/stock_sha256_lua.txt")
(cd "$SHM/ctest_nopool" && sha256sum -c --quiet "$BASE/out/stock_sha256_ctest.txt")
echo "NOPOOL_VS_POOLED_SHA256=100%_IDENTICAL"

# 3. Stock non-multiplexed perf stat (3 passes x <=4 events, 5 reps each) on pooled & nopool
run_perf_stat() {
  local tag="$1"
  local dir="$2"
  local extra="$3"
  local flags_str="$4"
  local list_file="$5"
  # Pass 1: total/user/kernel cycles + user instructions (4 events)
  $RUN "perfstat-$tag-p1" "$LOG" bash -c "cd '$dir' && taskset -c 2 perf stat -r 5 -j -e cycles,cycles:u,cycles:k,instructions:u -- '$BIN' $extra $flags_str \$(cat '$list_file') 2> '$BASE/out/perfstat_${tag}_p1.json'"
  # Pass 2: user cycles + L1D loads + L1D load misses + branches (4 events)
  $RUN "perfstat-$tag-p2" "$LOG" bash -c "cd '$dir' && taskset -c 2 perf stat -r 5 -j -e cycles:u,L1-dcache-loads:u,L1-dcache-load-misses:u,branch-misses:u -- '$BIN' $extra $flags_str \$(cat '$list_file') 2> '$BASE/out/perfstat_${tag}_p2.json'"
  # Pass 3: user cycles + L2 DC access + L2 DC miss + L2 IC+DC miss (4 events)
  $RUN "perfstat-$tag-p3" "$LOG" bash -c "cd '$dir' && taskset -c 2 perf stat -r 5 -j -e cycles:u,cpu/event=0x64,umask=0xf8/u,cpu/event=0x64,umask=0x08/u,cpu/event=0x64,umask=0x09/u -- '$BIN' $extra $flags_str \$(cat '$list_file') 2> '$BASE/out/perfstat_${tag}_p3.json'"
}

run_perf_stat "musl_pooled" "$SHM/musl" "" "${MUSL_FLAGS[*]}" "$BASE/corpora/musl1336.list"
run_perf_stat "musl_nopool" "$SHM/musl_nopool" "--no-preamble-pool" "${MUSL_FLAGS[*]}" "$BASE/corpora/musl1336.list"
run_perf_stat "lua_pooled"  "$SHM/lua" "" "${LUA_FLAGS[*]}" "$BASE/corpora/lua33.list"
run_perf_stat "lua_nopool"  "$SHM/lua_nopool" "--no-preamble-pool" "${LUA_FLAGS[*]}" "$BASE/corpora/lua33.list"
run_perf_stat "ctest_pooled" "$SHM/ctest" "" "${CTEST_FLAGS[*]}" "$BASE/corpora/ctest220.list"
run_perf_stat "ctest_nopool" "$SHM/ctest_nopool" "--no-preamble-pool" "${CTEST_FLAGS[*]}" "$BASE/corpora/ctest220.list"

echo "=== STOCK PREAMBLE STATS ==="
echo "--- MUSL ---"
tail -n 10 "$BASE/out/stock_musl_trace.txt"
echo "--- LUA ---"
tail -n 10 "$BASE/out/stock_lua_trace.txt"
echo "--- CTEST ---"
tail -n 10 "$BASE/out/stock_ctest_trace.txt"
