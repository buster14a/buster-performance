#!/usr/bin/env bash
set -uo pipefail
BASE="$HOME/buster-fast-bench/wf-review-claude"
WF="$BASE/bin/buster-wf"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
SQL="$CORPUS/sqlite/sqlite3.c"
RAD_ROOT="$HOME/buster-fast-bench/wf-vs-tape-agy/rad/raddebugger-tape-5b0d5f6"
LUA_SRC="$HOME/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src"
SHM=$(mktemp -d /dev/shm/claude-wfrev.XXXXXX)
OUT="$BASE/results/m3"; mkdir -p "$OUT"
trap 'rm -rf "$SHM"' EXIT
date -u +%FT%TZ; cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -4
st() { taskset -c 2 perf stat -e "$1" -- "${@:2}" 2>&1 | grep -E "^\s+[0-9]|bench|breakdown|not supported|not counted"; }
FULL=(--bench-warm 30 "$SQL" "$SHM/w.o" -I"$CORPUS/sqlite")
FRONT=(--bench-front 30 "$SQL" -I"$CORPUS/sqlite")
echo "== FULL sqlite (31 iters)"
st cycles:u,instructions:u,de_src_op_disp.x86_decoder:u,de_src_op_disp.op_cache:u,op_cache_hit_miss.op_cache_miss:u,op_cache_hit_miss.all_op_cache_accesses:u "$WF" "${FULL[@]}"
st cycles:u,ic_tag_hit_miss.instruction_cache_miss:u,ic_tag_hit_miss.all_instruction_cache_accesses:u,bp_redirects.resync:u,bp_redirects.ex_redir:u,de_op_queue_empty:u "$WF" "${FULL[@]}"
st cycles:u,ex_ret_ops:u,ex_ret_brn_tkn:u,ex_ret_brn_tkn_misp:u,bp_l2_btb_correct:u,ex_ret_fused_instr:u "$WF" "${FULL[@]}"
echo "== FRONT sqlite (31 iters)"
st cycles:u,instructions:u,branches:u,branch-misses:u,ic_cache_fill_l2:u,L1-dcache-load-misses:u "$WF" "${FRONT[@]}"
st cycles:u,ex_ret_ops:u,de_src_op_disp.x86_decoder:u,de_src_op_disp.op_cache:u,op_cache_hit_miss.op_cache_miss:u "$WF" "${FRONT[@]}"
taskset -c 2 perf stat -M PipelineL1 -- "$WF" "${FRONT[@]}" 2>&1 | grep -E "%slots|bench"
echo "== kernel profile, 15 cold sqlite compiles"
taskset -c 2 perf record -q -e cycles:k -c 10007 -o "$SHM/k.data" -- bash -c "for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15; do '$WF' -c -w -I'$CORPUS/sqlite' '$SQL' -o '$SHM/c.o'; done" > /dev/null 2>&1
perf report -i "$SHM/k.data" --stdio --sort comm,symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | head -40 > "$OUT/kernel.txt"
taskset -c 2 strace -c -f "$WF" -c -w -I"$CORPUS/sqlite" "$SQL" -o "$SHM/c.o" 2> "$OUT/strace-c.txt"
echo "== RAD raddbg_main warm 7 + counters"
cd "$RAD_ROOT/raddebugger/build"
RADF=(-nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103)
st cycles:u,instructions:u,branches:u,branch-misses:u,ic_cache_fill_l2:u,L1-dcache-load-misses:u "$WF" --bench-warm 7 ../src/raddbg/raddbg_main.c "$SHM/w.o" "${RADF[@]}"
taskset -c 2 perf stat -M PipelineL1 -- "$WF" --bench-warm 7 ../src/raddbg/raddbg_main.c "$SHM/w.o" "${RADF[@]}" 2>&1 | grep -E "%slots"
taskset -c 2 perf record -q -e cycles:u -c 40009 -o "$SHM/rad.data" -- "$WF" --bench-warm 7 ../src/raddbg/raddbg_main.c "$SHM/w.o" "${RADF[@]}" > /dev/null 2>&1
perf report -i "$SHM/rad.data" --stdio --sort symbol 2>/dev/null | grep -v "^#" | grep -v "^$" > "$OUT/rad-cycles.txt"
echo "== Lua 33 batch warm 15 + counters"
cd "$SHM"
LUAF=$(ls "$LUA_SRC"/*.c | grep -v luac.c)
st cycles:u,instructions:u,branches:u,branch-misses:u,ic_cache_fill_l2:u,L1-dcache-load-misses:u "$WF" --bench-batch 15 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -- $LUAF
taskset -c 2 perf stat -M PipelineL1 -- "$WF" --bench-batch 15 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -- $LUAF 2>&1 | grep -E "%slots"
taskset -c 2 perf record -q -e cycles:u -c 20011 -o "$SHM/lua.data" -- "$WF" --bench-batch 15 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -- $LUAF > /dev/null 2>&1
perf report -i "$SHM/lua.data" --stdio --sort symbol 2>/dev/null | grep -v "^#" | grep -v "^$" > "$OUT/lua-cycles.txt"
cat /proc/loadavg
echo M3_DONE
