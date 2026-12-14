#!/usr/bin/env bash
# Memo and sorted-order censuses on RAD's raddbg_main.c and on Lua's 33 units (one process).
set -uo pipefail
ROOT="$HOME/buster-fast-bench/4961-memo-claude"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
RAD="$HOME/buster-fast-bench/4961-neon/corpora/rad/raddebugger/build"
LUA="$HOME/buster-fast-bench/4961-neon/corpora/lua-5.4.8/src"
OUT="$ROOT/out/rad-lua"; mkdir -p "$OUT"
cd "$ROOT"
{ date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$OUT/before.txt"
S="$ROOT/src/sortc"
"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -DBUSTER_WF_FLAT=0 -DBUSTER_WF_MEMO_CENSUS=1 -D_exit=exit -I"$S/src" "$S/tools/wavefront/wf_driver.c" -o bin/sortc/buster-wf-memo -lm
RAD_FLAGS=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
(cd "$RAD" && taskset -c 2 "$ROOT/bin/sortc/buster-wf-memo" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/memo_rad.o > "$OUT/memo_raddbg.txt" 2>&1)
(cd "$RAD" && taskset -c 2 "$ROOT/bin/sortc/buster-wf-sort" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/memo_rad.o > "$OUT/sort_raddbg.txt" 2>&1)
mkdir -p /dev/shm/memo_lua_o
mapfile -t LUA_FILES < <(ls "$LUA"/*.c | grep -v /luac.c | sort)
(cd /dev/shm/memo_lua_o && taskset -c 2 "$ROOT/bin/sortc/buster-wf-memo" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}" > "$OUT/memo_lua.txt" 2>&1)
(cd /dev/shm/memo_lua_o && taskset -c 2 "$ROOT/bin/sortc/buster-wf-sort" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}" > "$OUT/sort_lua.txt" 2>&1)
rm -rf /dev/shm/memo_lua_o /dev/shm/memo_rad.o
{ date -u; cat /proc/loadavg; } > "$OUT/after.txt"
for f in memo_raddbg sort_raddbg memo_lua sort_lua; do echo "== $f"; tail -34 "$OUT/$f.txt" | grep -E "TOTAL|alt key|unit cycles|SORTED|units at depth|re-lowered|keys=" ; done
