#!/bin/bash
set -euo pipefail
D=~/buster-fast-bench/5238-deepseek
IN=$D/inputs
BASE=$D/buster-wf-cc-base2
HEAD=$D/buster-wf-cc-head2
WB=$D/wf_bench
CPU=2
COMMON=(--cpu "$CPU" --repeat 2 --sibling-max 2 --copies 1 --copy-dir /dev/shm --pair)
run_pair() {
  local label=$1 reps=$2; shift 2
  echo "=== $label ==="
  $WB "${COMMON[@]}" --reps "$reps" -- \
    base "$BASE" "$@" -o /dev/shm/out_b.o \
    ::: head "$HEAD" "$@" -o /dev/shm/out_h.o | tail -n 12
  rm -f /dev/shm/out_b.o /dev/shm/out_h.o
}
# Synthetic large sections (slab path on tmpfs; small source + header)
echo "=== sections_big ==="
$WB --cpu "$CPU" --reps 31 --repeat 2 --sibling-max 2 --copies 4 --copy-dir /dev/shm --pair -- \
  base "$BASE" -c "$D/sections_big.c" -o /dev/shm/sec_b.o \
  ::: head "$HEAD" -c "$D/sections_big.c" -o /dev/shm/sec_h.o | tail -n 15
rm -f /dev/shm/sec_b.o /dev/shm/sec_h.o
# RAD large single units on tmpfs (mapped path)
cd "$D/rad/build"
FREETYPE="$(pkg-config --cflags freetype2 2>/dev/null)"
RES="$(clang -print-resource-dir)"
RADFLAGS=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" "-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103" -nostdinc -I../src -I../local $FREETYPE -isystem "$RES/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
run_pair raddbg_shm 21 "${RADFLAGS[@]}" ../src/raddbg/raddbg_main.c
run_pair radbin_shm 21 "${RADFLAGS[@]}" ../src/radbin/radbin_main.c
run_pair lnk_shm 21 "${RADFLAGS[@]}" ../src/linker/lnk.c
# raddbg on btrfs slab path (direct rodata)
echo "=== raddbg_btrfs ==="
$WB --cpu "$CPU" --reps 21 --repeat 2 --sibling-max 2 --copies 4 --copy-dir /dev/shm --pair -- \
  base "$BASE" "${RADFLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$D/rad_btrfs_b.o" \
  ::: head "$HEAD" "${RADFLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$D/rad_btrfs_h.o" | tail -n 15
rm -f "$D/rad_btrfs_b.o" "$D/rad_btrfs_h.o"
# SQLite single on tmpfs
cd "$D"
run_pair sqlite3_shm 21 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I "$IN/corpus/sqlite" "$IN/corpus/sqlite/sqlite3.c"
# Batches (slab path)
lua=(); while IFS= read -r f; do lua+=("$f"); done < <(find "$IN/lua/src" -maxdepth 1 -type f -name "*.c" ! -name "luac.c" | LC_ALL=C sort)
ct=(); while IFS= read -r f; do ct+=("$f"); done < <(find "$IN/c-testsuite/tests/single-exec" -maxdepth 1 -type f -name "*.c" | LC_ALL=C sort)
echo "=== lua33_batch ==="
$WB --cpu "$CPU" --reps 21 --repeat 2 --sibling-max 2 --copies 1 --copy-dir /dev/shm --pair -- \
  base "$BASE" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}" \
  ::: head "$HEAD" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}" | tail -n 12
echo "=== ctest220_batch ==="
$WB --cpu "$CPU" --reps 21 --repeat 2 --sibling-max 2 --copies 1 --copy-dir /dev/shm --pair -- \
  base "$BASE" -w -c "${ct[@]}" \
  ::: head "$HEAD" -w -c "${ct[@]}" | tail -n 12
rm -f "$D"/*.o
