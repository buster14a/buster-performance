#!/usr/bin/env bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5099-opencode"
WB="$ROOT/bin/wf_bench"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$HOME/buster-fast-bench/4961-neon/corpora/rad/raddebugger/build"
LUA="$HOME/buster-fast-bench/4961-neon/corpora/lua-5.4.8/src"
RAD_FLAGS=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORPUS/libc/musl/arch/x86_64" -I"$CORPUS/libc/musl/arch/generic" -I"$CORPUS/musl-generated/obj/src/internal" -I"$CORPUS/libc/musl/src/include" -I"$CORPUS/libc/musl/src/internal" -I"$CORPUS/musl-generated/obj/include" -I"$CORPUS/libc/musl/include" -c)
rm -rf /dev/shm/wf5099
mkdir -p /dev/shm/wf5099/lua_o /dev/shm/wf5099/musl_o "$ROOT/results/raw_shm"
for p in 0 1040 2096; do
  cp --reflink=never "$ROOT/bin/base/buster-wf-cc-p$p" "/dev/shm/wf5099/base_p$p"
  cp --reflink=never "$ROOT/bin/head/buster-wf-cc-p$p" "/dev/shm/wf5099/head_p$p"
done

echo "=== Host snapshot (start) ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6

echo "=== radbin (7 reps x 3 placements) ==="
(cd "$RAD" && for p in 0 1040 2096; do
  "$WB" --reps 7 --bytes 10260000 --raw "$ROOT/results/raw_shm/radbin_p$p.raw" --pair -- base "/dev/shm/wf5099/base_p$p" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o /dev/shm/wf5099/b.o ::: head "/dev/shm/wf5099/head_p$p" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o /dev/shm/wf5099/h.o | tail -n 3
done)

echo "=== rad_lnk (7 reps x 3 placements) ==="
(cd "$RAD" && for p in 0 1040 2096; do
  "$WB" --reps 7 --bytes 11160000 --raw "$ROOT/results/raw_shm/rad_lnk_p$p.raw" --pair -- base "/dev/shm/wf5099/base_p$p" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o /dev/shm/wf5099/b.o ::: head "/dev/shm/wf5099/head_p$p" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o /dev/shm/wf5099/h.o | tail -n 3
done)

mapfile -t LUA_FILES < <(ls "$LUA"/*.c | grep -v /luac.c | sort)
echo "=== lua_batch (9 reps x 3 placements) ==="
(cd /dev/shm/wf5099/lua_o && for p in 0 1040 2096; do
  "$WB" --reps 9 --raw "$ROOT/results/raw_shm/lua_p$p.raw" --pair -- base "/dev/shm/wf5099/base_p$p" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}" ::: head "/dev/shm/wf5099/head_p$p" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}" | tail -n 3
done)

mapfile -t MUSL_FILES < "$ROOT/musl_files.txt"
echo "=== musl_batch (5 reps x 3 placements) ==="
(cd /dev/shm/wf5099/musl_o && for p in 0 1040 2096; do
  "$WB" --reps 5 --raw "$ROOT/results/raw_shm/musl_p$p.raw" --pair -- base "/dev/shm/wf5099/base_p$p" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" ::: head "/dev/shm/wf5099/head_p$p" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" | tail -n 3
done)

echo "=== Host snapshot (end) ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
rm -rf /dev/shm/wf5099
