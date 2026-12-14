#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/antigravity-perf"
BASE="$DIR/bin/compiler-cb306f781"
HEAD="$DIR/bin/compiler-5271f78c8"
H2="$DIR/results/final/hold2.sh"
SHM=$(mktemp -d /dev/shm/ag-pr4599-par.XXXXXX)
trap 'rm -rf "$SHM"' EXIT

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
sed "s|compiler-final|compiler-5271f78c8|g" "$DIR/results/final/lua.list" > "$SHM/lua_head.list"
sed "s|compiler-final|compiler-5271f78c8|g" "$DIR/results/final/musl.list" > "$SHM/musl_head.list"

mkdir -p "$SHM/sql" "$SHM/rad" "$SHM/lua_mf" "$SHM/lua_pp" "$SHM/musl_mf" "$SHM/musl_base" "$SHM/musl_pp_1336" "$SHM/musl_pp_all"

echo "=== 1. SQLITE .comment & EXECUTION ==="
"$HEAD" "${SQL_ARGS[@]}" -o "$SHM/sql/sqlite3.o"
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

echo "=== 2. RAD DEBUGGER 5 UNITY BUILDS .comment ==="
(
  cd /home/david/buster-fast-bench/tape-9700x-codex-YQxyEjQG/freeze/raddebugger/build
  source ../../options.sh
  for unit in ../src/metagen/metagen_main.c ../src/raddbg_server/raddbg_server_main.c ../src/radbin/radbin_main.c ../src/linker/lnk.c ../src/raddbg/raddbg_main.c; do
    bn=$(basename "$unit" .c)
    "$HEAD" --tape -c -w -O0 "${rad_flags[@]}" "$unit" -o "$SHM/rad/$bn.o"
    echo "RAD_${bn}_COMMENT=$(readelf -p .comment "$SHM/rad/$bn.o" | grep -o "buster[a-z -]*" | head -1)"
  done
)

echo "=== 3. LUA 5.4.8 (33 UNITS) .comment, MF-vs-PP PARITY, & EXECUTION ==="
(cd "$SHM/lua_mf" && taskset -c 2 "$HEAD" $LUA_ARGS)
"$HOME/buster-fast-bench/3743-claude/small/bin/runlist" -C "$SHM/lua_pp" "$SHM/lua_head.list"
LUA_TAPE=0; LUA_DIFFS=0; LUA_TOTAL=0
for f in "$SHM/lua_mf"/*.o; do
    LUA_TOTAL=$((LUA_TOTAL+1))
    b=$(basename "$f")
    readelf -p .comment "$f" | grep -q "buster tape" && LUA_TAPE=$((LUA_TAPE+1))
    cmp -s "$f" "$SHM/lua_pp/$b" || LUA_DIFFS=$((LUA_DIFFS+1))
done
echo "LUA_TAPE_COUNT=$LUA_TAPE/$LUA_TOTAL"
echo "LUA_MF_VS_PP_DIFFS=$LUA_DIFFS (out of $LUA_TOTAL)"
clang -o "$SHM/lua_mf/lua" "$SHM/lua_mf"/*.o -lm -ldl
"$SHM/lua_mf/lua" -e 'local s=0; for i=1,10000 do s=s+i end; local function fib(n) return n<2 and n or fib(n-1)+fib(n-2) end; local co=coroutine.create(function() coroutine.yield(42) return 99 end); local _,a=coroutine.resume(co); local _,b=coroutine.resume(co); print("LUA_EXEC", s, fib(20), a, b, string.gsub("buster-fast","fast","tape"))'

echo "=== 4. MUSL 1.2.5 (1336 MF & 1355 PP) .comment, MF-vs-PP PARITY, & STDERR PARITY ==="
(cd "$SHM/musl_mf" && taskset -c 2 "$HEAD" $MUSL_ARGS) 2>"$SHM/musl_mf.err"
(cd "$SHM/musl_base" && taskset -c 2 "$BASE" $MUSL_ARGS) 2>"$SHM/musl_base.err"
STDERR_RES=DIFF
cmp -s "$SHM/musl_mf.err" "$SHM/musl_base.err" && STDERR_RES=EXACT_MATCH
echo "MUSL_STDERR_VS_BASE=$STDERR_RES (head=$(wc -c < "$SHM/musl_mf.err")B base=$(wc -c < "$SHM/musl_base.err")B)"

# Build exact 1336-file per-proc list matching MUSL_ARGS
MUSL_ARGS="$MUSL_ARGS" HEAD="$HEAD" OUTLIST="$SHM/musl_1336.list" python3 -c '
import shlex, os
args = shlex.split(os.environ["MUSL_ARGS"])
flags, srcs = [], []
skip = False
for a in args:
    if skip: skip = False; continue
    if a == "--lanes": skip = True; continue
    if a.endswith(".c") and os.path.exists(a): srcs.append(a)
    else: flags.append(a)
head = os.environ["HEAD"]
with open(os.environ["OUTLIST"], "w") as f:
    for s in srcs:
        b = os.path.splitext(os.path.basename(s))[0] + ".o"
        f.write(" ".join([head] + flags + [s, "-o", b]) + "\n")
'
"$HOME/buster-fast-bench/3743-claude/small/bin/runlist" -C "$SHM/musl_pp_1336" "$SHM/musl_1336.list" 2>/dev/null
MUSL_DIFFS=0; MUSL_TAPE=0; MUSL_TOTAL=0
for f in "$SHM/musl_mf"/*.o; do
    MUSL_TOTAL=$((MUSL_TOTAL+1))
    b=$(basename "$f")
    readelf -p .comment "$f" | grep -q "buster tape" && MUSL_TAPE=$((MUSL_TAPE+1))
    cmp -s "$f" "$SHM/musl_pp_1336/$b" || MUSL_DIFFS=$((MUSL_DIFFS+1))
done
echo "MUSL_MF_TAPE_COUNT=$MUSL_TAPE/$MUSL_TOTAL"
echo "MUSL_MF_VS_PP_OBJ_DIFFS=$MUSL_DIFFS (out of $MUSL_TOTAL)"

# Also count .comment across all 1355 musl units
"$HOME/buster-fast-bench/3743-claude/small/bin/runlist" -C "$SHM/musl_pp_all" "$SHM/musl_head.list" 2>/dev/null
MUSL_ALL_TAPE=0; MUSL_ALL_TOTAL=0
for f in "$SHM/musl_pp_all"/*.o; do
    MUSL_ALL_TOTAL=$((MUSL_ALL_TOTAL+1))
    readelf -p .comment "$f" | grep -q "buster tape" && MUSL_ALL_TAPE=$((MUSL_ALL_TAPE+1))
done
echo "MUSL_ALL_PP_TAPE_COUNT=$MUSL_ALL_TAPE/$MUSL_ALL_TOTAL"
echo "=== PARITY_DONE ==="
