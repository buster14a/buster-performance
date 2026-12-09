#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/antigravity-perf"
BASE="$DIR/bin/compiler-cb306f781"
HEAD="$DIR/bin/compiler-5271f78c8"
S0="$DIR/bin/pr4599-shifts/compiler-0"
S16="$DIR/bin/pr4599-shifts/compiler-16"
S32="$DIR/bin/pr4599-shifts/compiler-32"
H2="$DIR/results/final/hold2.sh"
SHM=$(mktemp -d /dev/shm/ag-pr4599-ab.XXXXXX)
trap 'rm -rf "$SHM"' EXIT
EVENTS="task-clock,cycles:u,instructions:u,branch-misses:u,page-faults"

echo "=== BINARY SHA256 ==="
sha256sum "$BASE" "$HEAD" "$S0" "$S16" "$S32"
echo "=== HOST & TOOLCHAIN ==="
uname -a
cat /sys/kernel/mm/transparent_hugepage/enabled
lscpu | grep -E "Model name|CPU\(s\)|Thread|Core|Socket"

SQL_ARGS=(
  -c
  --predefines /var/lib/buster-9700x/corpora/preprocessor-391e729af658/provenance/gnu17-pinned-predefines.txt
  --clang-features --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
  -isystem /var/lib/buster-9700x/corpora/preprocessor-391e729af658/headers/usr/lib/clang/23/include
  -isystem /var/lib/buster-9700x/corpora/preprocessor-391e729af658/headers/usr/local/include
  -isystem /var/lib/buster-9700x/corpora/preprocessor-391e729af658/headers/usr/include
  -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE
  -I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
  /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c
)
LUA_ARGS=$(grep -m1 "taskset -c 2 .*--lanes 1 -std=gnu99" "$H2" | sed "s|.*--lanes 1|--lanes 1|")
MUSL_ARGS=$(grep -m1 "taskset -c 2 .*--lanes 1 -std=c99" "$H2" | sed "s|.*--lanes 1|--lanes 1|")
sed "s|compiler-final|compiler-cb306f781|g" "$DIR/results/final/lua.list" > "$SHM/lua_base.list"
sed "s|compiler-final|compiler-5271f78c8|g" "$DIR/results/final/lua.list" > "$SHM/lua_head.list"
sed "s|compiler-final|compiler-cb306f781|g" "$DIR/results/final/musl.list" > "$SHM/musl_base.list"
sed "s|compiler-final|compiler-5271f78c8|g" "$DIR/results/final/musl.list" > "$SHM/musl_head.list"

run_stat() {
    local label="$1"; shift
    echo "--- $label ---"
    taskset -c 2 perf stat -r "$1" -e "$EVENTS" "${@:2}" 2>&1 | grep -E "task-clock|cycles:u|instructions:u|branch-misses|page-faults|seconds time elapsed"
}

echo "=== 1. INTERLEAVED A/B (cb306f781 vs 5271f78c8, taskset -c 2) ==="
mkdir -p "$SHM/sql" "$SHM/ab_lua_b" "$SHM/ab_lua_h" "$SHM/ab_musl_b" "$SHM/ab_musl_h"
"$BASE" "${SQL_ARGS[@]}" -o "$SHM/sql/w.o"
"$HEAD" "${SQL_ARGS[@]}" -o "$SHM/sql/w.o"
run_stat "SQLITE BASE-1 (r=5)" 5 "$BASE" "${SQL_ARGS[@]}" -o "$SHM/sql/a.o"
run_stat "SQLITE HEAD-1 (r=5)" 5 "$HEAD" "${SQL_ARGS[@]}" -o "$SHM/sql/b.o"
run_stat "SQLITE BASE-2 (r=5)" 5 "$BASE" "${SQL_ARGS[@]}" -o "$SHM/sql/a.o"
run_stat "SQLITE HEAD-2 (r=5)" 5 "$HEAD" "${SQL_ARGS[@]}" -o "$SHM/sql/b.o"

(
  cd /home/david/buster-fast-bench/tape-9700x-codex-YQxyEjQG/freeze/raddebugger/build
  source ../../options.sh
  for unit in ../src/metagen/metagen_main.c ../src/raddbg_server/raddbg_server_main.c ../src/radbin/radbin_main.c ../src/linker/lnk.c ../src/raddbg/raddbg_main.c; do
    bn=$(basename "$unit" .c)
    "$BASE" --tape -c -w -O0 "${rad_flags[@]}" "$unit" -o "$SHM/$bn.base.o"
    "$HEAD" --tape -c -w -O0 "${rad_flags[@]}" "$unit" -o "$SHM/$bn.head.o"
    run_stat "RAD $bn BASE (r=3)" 3 "$BASE" --tape -c -w -O0 "${rad_flags[@]}" "$unit" -o "$SHM/$bn.base.o"
    run_stat "RAD $bn HEAD (r=3)" 3 "$HEAD" --tape -c -w -O0 "${rad_flags[@]}" "$unit" -o "$SHM/$bn.head.o"
  done
)

run_stat "LUA PER-PROC BASE (r=5)" 5 "$HOME/buster-fast-bench/3743-claude/small/bin/runlist" -C "$SHM/ab_lua_b" "$SHM/lua_base.list"
run_stat "LUA PER-PROC HEAD (r=5)" 5 "$HOME/buster-fast-bench/3743-claude/small/bin/runlist" -C "$SHM/ab_lua_h" "$SHM/lua_head.list"
(cd "$SHM/ab_lua_b" && run_stat "LUA LANES-1 BASE (r=5)" 5 "$BASE" $LUA_ARGS)
(cd "$SHM/ab_lua_h" && run_stat "LUA LANES-1 HEAD (r=5)" 5 "$HEAD" $LUA_ARGS)

run_stat "MUSL PER-PROC BASE (r=3)" 3 bash -c "\"$HOME/buster-fast-bench/3743-claude/small/bin/runlist\" -C \"$SHM/ab_musl_b\" \"$SHM/musl_base.list\" 2>/dev/null"
run_stat "MUSL PER-PROC HEAD (r=3)" 3 bash -c "\"$HOME/buster-fast-bench/3743-claude/small/bin/runlist\" -C \"$SHM/ab_musl_h\" \"$SHM/musl_head.list\" 2>/dev/null"
(cd "$SHM/ab_musl_b" && run_stat "MUSL LANES-1 BASE (r=3)" 3 bash -c "\"$BASE\" $MUSL_ARGS 2>/dev/null")
(cd "$SHM/ab_musl_h" && run_stat "MUSL LANES-1 HEAD (r=3)" 3 bash -c "\"$HEAD\" $MUSL_ARGS 2>/dev/null")

echo "=== 2. 3-PLACEMENT CODE-SHIFT CHECK (c_tape.c shifts 0, 16, 32) ==="
"$S0" "${SQL_ARGS[@]}" -o "$SHM/sql/w0.o"; "$S16" "${SQL_ARGS[@]}" -o "$SHM/sql/w16.o"; "$S32" "${SQL_ARGS[@]}" -o "$SHM/sql/w32.o"
run_stat "SHIFT SQLITE BASE (r=5)" 5 "$BASE" "${SQL_ARGS[@]}" -o "$SHM/sql/sb.o"
run_stat "SHIFT SQLITE S0 (r=5)" 5 "$S0" "${SQL_ARGS[@]}" -o "$SHM/sql/s0.o"
run_stat "SHIFT SQLITE S16 (r=5)" 5 "$S16" "${SQL_ARGS[@]}" -o "$SHM/sql/s16.o"
run_stat "SHIFT SQLITE S32 (r=5)" 5 "$S32" "${SQL_ARGS[@]}" -o "$SHM/sql/s32.o"
(
  cd /home/david/buster-fast-bench/tape-9700x-codex-YQxyEjQG/freeze/raddebugger/build
  source ../../options.sh
  run_stat "SHIFT RAD raddbg_main BASE (r=3)" 3 "$BASE" --tape -c -w -O0 "${rad_flags[@]}" ../src/raddbg/raddbg_main.c -o "$SHM/rad.sb.o"
  run_stat "SHIFT RAD raddbg_main S0 (r=3)" 3 "$S0" --tape -c -w -O0 "${rad_flags[@]}" ../src/raddbg/raddbg_main.c -o "$SHM/rad.s0.o"
  run_stat "SHIFT RAD raddbg_main S16 (r=3)" 3 "$S16" --tape -c -w -O0 "${rad_flags[@]}" ../src/raddbg/raddbg_main.c -o "$SHM/rad.s16.o"
  run_stat "SHIFT RAD raddbg_main S32 (r=3)" 3 "$S32" --tape -c -w -O0 "${rad_flags[@]}" ../src/raddbg/raddbg_main.c -o "$SHM/rad.s32.o"
)
(cd "$SHM/ab_lua_h" && run_stat "SHIFT LUA LANES-1 S0 (r=5)" 5 "$S0" $LUA_ARGS)
(cd "$SHM/ab_lua_h" && run_stat "SHIFT LUA LANES-1 S16 (r=5)" 5 "$S16" $LUA_ARGS)
(cd "$SHM/ab_lua_h" && run_stat "SHIFT LUA LANES-1 S32 (r=5)" 5 "$S32" $LUA_ARGS)
(cd "$SHM/ab_musl_h" && run_stat "SHIFT MUSL LANES-1 S0 (r=3)" 3 bash -c "\"$S0\" $MUSL_ARGS 2>/dev/null")
(cd "$SHM/ab_musl_h" && run_stat "SHIFT MUSL LANES-1 S16 (r=3)" 3 bash -c "\"$S16\" $MUSL_ARGS 2>/dev/null")
(cd "$SHM/ab_musl_h" && run_stat "SHIFT MUSL LANES-1 S32 (r=3)" 3 bash -c "\"$S32\" $MUSL_ARGS 2>/dev/null")
echo "=== AB_AND_SHIFTS_DONE ==="
