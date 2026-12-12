#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/wf-vs-tape-agy"
TAPE="$BASE/bin/compiler-tape"
WF="$BASE/bin/buster-wf"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
RES="$BASE/results"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC="$HOME/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src"
LUA_SCRIPTS="$HOME/buster-fast-bench/wf-m1/lua"
SYN="$BASE/synth"
export EXCLUSIVE_OWNER=agy-wf-vs-tape
export EXCLUSIVE_LINK=antigravity-session-ca55cf90

SHM=$(mktemp -d /dev/shm/agy-runtime.XXXXXX)
trap 'rm -rf "$SHM"' EXIT

echo "=== Building Lua 5.4.8 (3 link orders each), SQLite CLI, and Synthetic Compute Kernel ==="
mkdir -p "$SHM/lua_t" "$SHM/lua_w" "$SHM/lua_c" "$SHM/bins"

# 1. Compile Lua 5.4.8 objects once per compiler
LUA_FILES=()
for f in "$LUA_SRC"/*.c; do
    [ "$(basename "$f")" = "luac.c" ] && continue
    LUA_FILES+=("$f")
done
LUA_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
(cd "$SHM/lua_t" && "$TAPE" --lanes 1 "${LUA_FLAGS[@]}" -c "${LUA_FILES[@]}")
(cd "$SHM/lua_w" && "$WF" "${LUA_FLAGS[@]}" -c "${LUA_FILES[@]}")
(cd "$SHM/lua_c" && for f in "${LUA_FILES[@]}"; do "$CLANG" -O0 "${LUA_FLAGS[@]}" -c "$f"; done)

# 2. Relink Lua in 3 fixed recorded object-order permutations (per profiling.md #1450)
python3 - "$SHM" "$CLANG" "$RES" << 'PY'
import glob, json, os, random, subprocess, sys
shm, clang, res = sys.argv[1:4]
objs = sorted(os.path.basename(p) for p in glob.glob(f"{shm}/lua_c/*.o"))
rng = random.Random(20261212)
perm2 = list(objs); rng.shuffle(perm2)
orders = {
    "order0_alpha": objs,
    "order1_rev": list(reversed(objs)),
    "order2_shuf": perm2,
}
with open(f"{res}/lua_link_orders.json", "w") as f:
    json.dump(orders, f, indent=2)
for tag, d in [("clang0", "lua_c"), ("tape", "lua_t"), ("wf", "lua_w")]:
    for oname, olist in orders.items():
        cmd = [clang, "-no-pie"] + [f"{shm}/{d}/{o}" for o in olist] + ["-lm", "-ldl", "-o", f"{shm}/bins/lua_{tag}_{oname}"]
        subprocess.run(cmd, check=True)
PY

# 3. Compile & link SQLite 3.53.2 CLI (sqlite3.c + shell.c)
SQL_FLAGS=(-w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$CORPUS/sqlite")
"$TAPE" -c "${SQL_FLAGS[@]}" "$CORPUS/sqlite/sqlite3.c" -o "$SHM/sql_t.o"
"$TAPE" -c "${SQL_FLAGS[@]}" "$CORPUS/sqlite/shell.c" -o "$SHM/sh_t.o"
"$CLANG" -no-pie "$SHM/sql_t.o" "$SHM/sh_t.o" -lm -ldl -lpthread -o "$SHM/bins/sqlite_tape"

"$WF" -c "${SQL_FLAGS[@]}" "$CORPUS/sqlite/sqlite3.c" -o "$SHM/sql_w.o"
"$WF" -c "${SQL_FLAGS[@]}" "$CORPUS/sqlite/shell.c" -o "$SHM/sh_w.o"
"$CLANG" -no-pie "$SHM/sql_w.o" "$SHM/sh_w.o" -lm -ldl -lpthread -o "$SHM/bins/sqlite_wf"

"$CLANG" -O0 -c "${SQL_FLAGS[@]}" "$CORPUS/sqlite/sqlite3.c" -o "$SHM/sql_c.o"
"$CLANG" -O0 -c "${SQL_FLAGS[@]}" "$CORPUS/sqlite/shell.c" -o "$SHM/sh_c.o"
"$CLANG" -no-pie "$SHM/sql_c.o" "$SHM/sh_c.o" -lm -ldl -lpthread -o "$SHM/bins/sqlite_clang0"

cat > "$SHM/bench.sql" << 'SQL'
CREATE TABLE t1(id INTEGER PRIMARY KEY, k INTEGER, v INTEGER, s TEXT);
WITH RECURSIVE cnt(x) AS (
    SELECT 1 UNION ALL SELECT x+1 FROM cnt WHERE x < 40000
)
INSERT INTO t1(id, k, v, s)
SELECT x, (x * 2654435761) & 1023, (x * 1103515245 + 12345) & 65535, 'row_' || (x % 97)
FROM cnt;
CREATE INDEX idx_t1_k ON t1(k);
CREATE INDEX idx_t1_s ON t1(s);
SELECT k % 16 AS bucket, COUNT(*), SUM(v), MIN(v), MAX(v) FROM t1 GROUP BY bucket ORDER BY bucket;
SELECT a.s, COUNT(*), SUM(a.v + b.v)
FROM t1 a JOIN t1 b ON a.id = b.id + 1
WHERE a.k < 256
GROUP BY a.s
ORDER BY a.s
LIMIT 20;
UPDATE t1 SET v = (v * 3 + k) & 65535 WHERE k < 512;
SELECT COUNT(*), SUM(v) FROM t1;
SQL

# 4. Synthetic integer/struct loop kernel runtime benchmark
cat > "$SHM/syn_loop_drv.c" << 'C'
#include <stdio.h>
extern int wf_corpus_verify(void);
int main(void) {
    int acc = 0;
    for (int i = 0; i < 40000; i += 1) {
        acc ^= wf_corpus_verify() + i;
    }
    printf("%d\n", acc);
    return 0;
}
C
"$CLANG" -O0 -c "$SHM/syn_loop_drv.c" -o "$SHM/syn_loop_drv.o"
"$TAPE" -w -c "$SYN/wf_9m5.c" -o "$SHM/wf9_t.o"
"$WF" -w -c "$SYN/wf_9m5.c" -o "$SHM/wf9_w.o"
"$CLANG" -O0 -fwrapv -w -c "$SYN/wf_9m5.c" -o "$SHM/wf9_c.o"
"$CLANG" -no-pie "$SHM/wf9_t.o" "$SHM/syn_loop_drv.o" -o "$SHM/bins/syn_loop_tape"
"$CLANG" -no-pie "$SHM/wf9_w.o" "$SHM/syn_loop_drv.o" -o "$SHM/bins/syn_loop_wf"
"$CLANG" -no-pie "$SHM/wf9_c.o" "$SHM/syn_loop_drv.o" -o "$SHM/bins/syn_loop_clang0"

# 5. Verify 100% byte-identical stdout across clang -O0, tape, and wf BEFORE timing!
echo "=== Output Correctness Parity Checks ==="
for script in arithmetic calls closures strings tables; do
    "$SHM/bins/lua_clang0_order0_alpha" "$LUA_SCRIPTS/$script.lua" > "$SHM/out_c.txt"
    for oname in order0_alpha order1_rev order2_shuf; do
        "$SHM/bins/lua_tape_$oname" "$LUA_SCRIPTS/$script.lua" > "$SHM/out_t.txt"
        "$SHM/bins/lua_wf_$oname" "$LUA_SCRIPTS/$script.lua" > "$SHM/out_w.txt"
        cmp -s "$SHM/out_c.txt" "$SHM/out_t.txt" || { echo "MISMATCH lua tape $script $oname"; exit 1; }
        cmp -s "$SHM/out_c.txt" "$SHM/out_w.txt" || { echo "MISMATCH lua wf $script $oname"; exit 1; }
    done
    echo "  Lua $script.lua: 3/3 layouts PASS byte-identical vs clang -O0"
done

"$SHM/bins/sqlite_clang0" :memory: < "$SHM/bench.sql" > "$SHM/sql_c.out"
"$SHM/bins/sqlite_tape"   :memory: < "$SHM/bench.sql" > "$SHM/sql_t.out"
"$SHM/bins/sqlite_wf"     :memory: < "$SHM/bench.sql" > "$SHM/sql_w.out"
cmp -s "$SHM/sql_c.out" "$SHM/sql_t.out" || { echo "MISMATCH sqlite tape"; exit 1; }
cmp -s "$SHM/sql_c.out" "$SHM/sql_w.out" || { echo "MISMATCH sqlite wf"; exit 1; }
echo "  SQLite CLI bench.sql: PASS byte-identical vs clang -O0 ($(wc -l < "$SHM/sql_c.out") lines)"

out_c=$("$SHM/bins/syn_loop_clang0")
out_t=$("$SHM/bins/syn_loop_tape")
out_w=$("$SHM/bins/syn_loop_wf")
[ "$out_c" = "$out_t" ] && [ "$out_c" = "$out_w" ] || { echo "MISMATCH syn_loop: $out_c $out_t $out_w"; exit 1; }
echo "  Synthetic loop kernel: PASS ($out_c == $out_t == $out_w)"

# 6. Build JSON plan for interleaved runtime measurements
python3 - "$SHM" "$LUA_SCRIPTS" << 'PY'
import json, sys
shm, lua_scripts = sys.argv[1:3]
plan = {"benchmarks": []}
for script in ["arithmetic", "calls", "closures", "strings", "tables"]:
    for oname in ["order0_alpha", "order1_rev", "order2_shuf"]:
        plan["benchmarks"].append({
            "name": f"rt_lua_{script}_{oname}",
            "src_bytes": 0, "units": 1, "rounds": 7, "perf_reps": 3,
            "notes": f"Lua 5.4.8 runtime {script}.lua ({oname})",
            "variants": [
                {"id": "tape",   "cmd": [f"{shm}/bins/lua_tape_{oname}", f"{lua_scripts}/{script}.lua"]},
                {"id": "wf",     "cmd": [f"{shm}/bins/lua_wf_{oname}", f"{lua_scripts}/{script}.lua"]},
                {"id": "clang0", "cmd": [f"{shm}/bins/lua_clang0_{oname}", f"{lua_scripts}/{script}.lua"]},
            ],
        })
plan["benchmarks"].append({
    "name": "rt_sqlite_bench_sql",
    "src_bytes": 0, "units": 1, "rounds": 9, "perf_reps": 5,
    "notes": "SQLite 3.53.2 CLI runtime (40k inserts + 2 indexes + joins + group by + update)",
    "variants": [
        {"id": "tape",   "cmd": ["bash", "-c", f"{shm}/bins/sqlite_tape :memory: < {shm}/bench.sql"]},
        {"id": "wf",     "cmd": ["bash", "-c", f"{shm}/bins/sqlite_wf :memory: < {shm}/bench.sql"]},
        {"id": "clang0", "cmd": ["bash", "-c", f"{shm}/bins/sqlite_clang0 :memory: < {shm}/bench.sql"]},
    ],
})
plan["benchmarks"].append({
    "name": "rt_syn_wf9m5_loop",
    "src_bytes": 0, "units": 1, "rounds": 9, "perf_reps": 5,
    "notes": "Synthetic wf_9m5 integer/struct/loop compute kernel (40,000 iters)",
    "variants": [
        {"id": "tape",   "cmd": [f"{shm}/bins/syn_loop_tape"]},
        {"id": "wf",     "cmd": [f"{shm}/bins/syn_loop_wf"]},
        {"id": "clang0", "cmd": [f"{shm}/bins/syn_loop_clang0"]},
    ],
})
with open(f"{shm}/plan_runtime.json", "w") as f:
    json.dump(plan, f, indent=2)
PY

echo "=== RUNTIME HOLD: Lua (3 layouts x 5 scripts), SQLite CLI, Synthetic Loop ==="
EXCLUSIVE_TITLE="Runtime Hold: Lua + SQLite + Synth generated code" \
  "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 240 \
  bash -c "ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
python3 \"$BASE/scripts/bench_ab.py\" --plan \"$SHM/plan_runtime.json\" --out \"$RES/runtime.json\" --cpu 2
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6"

echo "RUNTIME_ALL_DONE"
