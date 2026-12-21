#!/bin/bash
set -euo pipefail
D=~/buster-fast-bench/5238-deepseek
IN=$D/inputs
BASE=$D/buster-wf-cc-base
HEAD=$D/buster-wf-cc-head
WB=$D/wf_bench
CPU=2
cd "$D/rad/build"
FREETYPE="$(pkg-config --cflags freetype2 2>/dev/null)"
RES="$(clang -print-resource-dir)"
RADFLAGS=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" "-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103" -nostdinc -I../src -I../local $FREETYPE -isystem "$RES/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
echo "=== radbin_shm copies4 ==="
$WB --cpu "$CPU" --reps 31 --repeat 2 --sibling-max 2 --copies 4 --copy-dir /dev/shm --pair -- \
  base "$BASE" "${RADFLAGS[@]}" ../src/radbin/radbin_main.c -o /dev/shm/out_b.o \
  ::: head "$HEAD" "${RADFLAGS[@]}" ../src/radbin/radbin_main.c -o /dev/shm/out_h.o | tail -n 15
rm -f /dev/shm/out_b.o /dev/shm/out_h.o
cd "$D"
lua=(); while IFS= read -r f; do lua+=("$f"); done < <(find "$IN/lua/src" -maxdepth 1 -type f -name "*.c" ! -name "luac.c" | LC_ALL=C sort)
echo "=== lua33_batch copies4 ==="
$WB --cpu "$CPU" --reps 31 --repeat 2 --sibling-max 2 --copies 4 --copy-dir /dev/shm --pair -- \
  base "$BASE" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}" \
  ::: head "$HEAD" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}" | tail -n 15
rm -f "$D"/*.o
