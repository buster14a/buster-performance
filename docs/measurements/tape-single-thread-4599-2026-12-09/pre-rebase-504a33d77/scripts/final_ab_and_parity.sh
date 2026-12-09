#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/antigravity-perf"
BASE="$DIR/bin/compiler-base"
FIN="$DIR/bin/compiler-final"
H2="$DIR/results/final/hold2.sh"
SHM=$(mktemp -d /dev/shm/ag-final-ab.XXXXXX)
trap 'rm -rf "$SHM"' EXIT
EVENTS="task-clock,cycles:u,instructions:u,branch-misses:u,page-faults"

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

echo "=== 1. RUNTIME EXECUTION & PARITY VERIFICATION ==="
mkdir -p "$SHM/lua_mf" "$SHM/lua_pp" "$SHM/musl_mf" "$SHM/musl_pp" "$SHM/musl_base" "$SHM/sql"
"$FIN" "${SQL_ARGS[@]}" -o "$SHM/sql/sqlite3.o"
echo "SQLITE_COMMENT=$(readelf -p .comment "$SHM/sql/sqlite3.o" | grep -o "buster[a-z -]*" | head -1)"
cat << 'CEND' > "$SHM/sql/test.c"
#include <stdio.h>
#include "sqlite3.h"
int main(void) {
    sqlite3 *db = 0;
    if (sqlite3_open(":memory:", &db) != SQLITE_OK) return 1;
    if (sqlite3_exec(db, "CREATE TABLE t(x INT); INSERT INTO t VALUES (10),(20),(30),(40);", 0, 0, 0) != SQLITE_OK) return 2;
    sqlite3_stmt *st = 0;
    if (sqlite3_prepare_v2(db, "SELECT SUM(x), COUNT(*) FROM t;", -1, &st, 0) != SQLITE_OK) return 3;
    int rc = sqlite3_step(st);
    int sum = sqlite3_column_int(st, 0), cnt = sqlite3_column_int(st, 1);
    printf("SQLITE_EXEC sum=%d cnt=%d rc=%d\n", sum, cnt, rc == SQLITE_ROW);
    sqlite3_finalize(st);
    sqlite3_close(db);
    return (sum == 100 && cnt == 4) ? 0 : 4;
}
CEND
clang -O0 -I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite "$SHM/sql/test.c" "$SHM/sql/sqlite3.o" -o "$SHM/sql/test_sqlite" -lm -ldl
"$SHM/sql/test_sqlite"

(cd "$SHM/lua_mf" && taskset -c 2 "$FIN" $LUA_ARGS)
"$HOME/buster-fast-bench/3743-claude/small/bin/runlist" -C "$SHM/lua_pp" "$DIR/results/final/lua.list"
LUA_DIFFS=0
for f in "$SHM/lua_mf"/*.o; do
    b=$(basename "$f")
    cmp -s "$f" "$SHM/lua_pp/$b" || LUA_DIFFS=$((LUA_DIFFS+1))
done
echo "LUA_MF_VS_PP_DIFFS=$LUA_DIFFS (out of $(ls "$SHM/lua_mf"/*.o | wc -l))"
clang -o "$SHM/lua_mf/lua" "$SHM/lua_mf"/*.o -lm -ldl
"$SHM/lua_mf/lua" -e 'local s=0; for i=1,10000 do s=s+i end; local function fib(n) return n<2 and n or fib(n-1)+fib(n-2) end; local co=coroutine.create(function() coroutine.yield(42) return 99 end); local _,a=coroutine.resume(co); local _,b=coroutine.resume(co); print("LUA_EXEC", s, fib(20), a, b, string.gsub("buster-fast","fast","tape"))'

(cd "$SHM/musl_mf" && taskset -c 2 "$FIN" $MUSL_ARGS) 2>"$SHM/musl_mf.err"
(cd "$SHM/musl_base" && taskset -c 2 "$BASE" $MUSL_ARGS) 2>"$SHM/musl_base.err"
# Compare final --lanes 1 against final per-proc (subset of 1336 deduplicated basenames)
"$HOME/buster-fast-bench/3743-claude/small/bin/runlist" -C "$SHM/musl_pp" "$DIR/results/final/musl.list" 2>/dev/null || true
MUSL_BASE_STDERR_MATCH=DIFF
cmp -s "$SHM/musl_mf.err" "$SHM/musl_base.err" && MUSL_BASE_STDERR_MATCH=EXACT_MATCH
echo "MUSL_STDERR_VS_BASE=$MUSL_BASE_STDERR_MATCH (final=$(wc -c < "$SHM/musl_mf.err")B base=$(wc -c < "$SHM/musl_base.err")B)"
MUSL_BASE_OBJ_DIFFS=0
for f in "$SHM/musl_mf"/*.o; do
    b=$(basename "$f")
    cmp -s "$f" "$SHM/musl_base/$b" || MUSL_BASE_OBJ_DIFFS=$((MUSL_BASE_OBJ_DIFFS+1))
done
echo "MUSL_OBJ_DIFFS_VS_BASE=$MUSL_BASE_OBJ_DIFFS (out of $(ls "$SHM/musl_mf"/*.o | wc -l))"
# Also verify final --lanes 1 matches final per-proc on 50 sampled non-colliding musl files
MUSL_MF_VS_PP_DIFFS=0
MUSL_MF_VS_PP_CHECKED=0
for f in $(ls "$SHM/musl_mf"/*.o | head -n 200); do
    b=$(basename "$f")
    if [ -f "$SHM/musl_pp/$b" ]; then
        MUSL_MF_VS_PP_CHECKED=$((MUSL_MF_VS_PP_CHECKED+1))
        cmp -s "$f" "$SHM/musl_pp/$b" || MUSL_MF_VS_PP_DIFFS=$((MUSL_MF_VS_PP_DIFFS+1))
    fi
done
echo "MUSL_MF_VS_PP_SAMPLE_DIFFS=$MUSL_MF_VS_PP_DIFFS (checked $MUSL_MF_VS_PP_CHECKED)"

echo "=== 2. INTERLEAVED A/B (BASE vs FINAL, SAME EXCLUSIVE HOLD, taskset -c 2) ==="
run_stat() {
    local label="$1"; shift
    echo "--- $label ---"
    taskset -c 2 perf stat -r "$1" -e "$EVENTS" "${@:2}" 2>&1 | grep -E "task-clock|cycles:u|instructions:u|branch-misses|page-faults|seconds time elapsed"
}

# Warmup
"$BASE" "${SQL_ARGS[@]}" -o "$SHM/sql/w.o"
"$FIN" "${SQL_ARGS[@]}" -o "$SHM/sql/w.o"
run_stat "SQLITE BASE (r=5)" 5 "$BASE" "${SQL_ARGS[@]}" -o "$SHM/sql/a.o"
run_stat "SQLITE FINAL (r=5)" 5 "$FIN" "${SQL_ARGS[@]}" -o "$SHM/sql/b.o"
run_stat "SQLITE BASE-2 (r=5)" 5 "$BASE" "${SQL_ARGS[@]}" -o "$SHM/sql/a.o"
run_stat "SQLITE FINAL-2 (r=5)" 5 "$FIN" "${SQL_ARGS[@]}" -o "$SHM/sql/b.o"

(
  cd /home/david/buster-fast-bench/tape-9700x-codex-YQxyEjQG/freeze/raddebugger/build
  source ../../options.sh
  for unit in ../src/metagen/metagen_main.c ../src/raddbg_server/raddbg_server_main.c ../src/radbin/radbin_main.c ../src/linker/lnk.c ../src/raddbg/raddbg_main.c; do
    bn=$(basename "$unit" .c)
    "$BASE" --tape -c -w -O0 "${rad_flags[@]}" "$unit" -o "$SHM/$bn.base.o"
    "$FIN" --tape -c -w -O0 "${rad_flags[@]}" "$unit" -o "$SHM/$bn.fin.o"
    echo "RAD_${bn}_COMMENT=$(readelf -p .comment "$SHM/$bn.fin.o" | grep -o "buster[a-z -]*" | head -1)"
    run_stat "RAD $bn BASE (r=3)" 3 "$BASE" --tape -c -w -O0 "${rad_flags[@]}" "$unit" -o "$SHM/$bn.base.o"
    run_stat "RAD $bn FINAL (r=3)" 3 "$FIN" --tape -c -w -O0 "${rad_flags[@]}" "$unit" -o "$SHM/$bn.fin.o"
  done
)

# Lua per-proc & --lanes 1 interleaved
sed "s|compiler-final|compiler-base|g" "$DIR/results/final/lua.list" > "$SHM/lua_base.list"
mkdir -p "$SHM/ab_lua_b" "$SHM/ab_lua_f"
run_stat "LUA PER-PROC BASE (r=5)" 5 "$HOME/buster-fast-bench/3743-claude/small/bin/runlist" -C "$SHM/ab_lua_b" "$SHM/lua_base.list"
run_stat "LUA PER-PROC FINAL (r=5)" 5 "$HOME/buster-fast-bench/3743-claude/small/bin/runlist" -C "$SHM/ab_lua_f" "$DIR/results/final/lua.list"
(cd "$SHM/ab_lua_b" && run_stat "LUA LANES-1 BASE (r=5)" 5 "$BASE" $LUA_ARGS)
(cd "$SHM/ab_lua_f" && run_stat "LUA LANES-1 FINAL (r=5)" 5 "$FIN" $LUA_ARGS)

# musl per-proc & --lanes 1 interleaved
sed "s|compiler-final|compiler-base|g" "$DIR/results/final/musl.list" > "$SHM/musl_base.list"
mkdir -p "$SHM/ab_musl_b" "$SHM/ab_musl_f"
run_stat "MUSL PER-PROC BASE (r=3)" 3 bash -c "\"$HOME/buster-fast-bench/3743-claude/small/bin/runlist\" -C \"$SHM/ab_musl_b\" \"$SHM/musl_base.list\" 2>/dev/null"
run_stat "MUSL PER-PROC FINAL (r=3)" 3 bash -c "\"$HOME/buster-fast-bench/3743-claude/small/bin/runlist\" -C \"$SHM/ab_musl_f\" \"$DIR/results/final/musl.list\" 2>/dev/null"
(cd "$SHM/ab_musl_b" && run_stat "MUSL LANES-1 BASE (r=3)" 3 bash -c "\"$BASE\" $MUSL_ARGS 2>/dev/null")
(cd "$SHM/ab_musl_f" && run_stat "MUSL LANES-1 FINAL (r=3)" 3 bash -c "\"$FIN\" $MUSL_ARGS 2>/dev/null")
echo "=== DONE ==="
