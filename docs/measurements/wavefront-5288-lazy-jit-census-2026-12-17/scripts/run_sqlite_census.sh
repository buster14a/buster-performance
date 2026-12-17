#!/usr/bin/env bash
# Per-command exclusive.sh runner for SQLite (#5288 census) on benchpress.
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/census-5288"
CL="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
LOCK="$HOME/buster-fast-bench/exclusive.sh"
SQL_DIR="/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite"
SPEEDTEST_C="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/speedtest1.c"

export EXCLUSIVE_OWNER="antigravity-5288"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5288"

W="$ROOT/work/sqlite"
R="$ROOT/raw/sqlite"
rm -rf "$W" "$R"
mkdir -p "$W" "$R"

FLAGS=(-w -I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)

# Write SQL smoke scripts + Claude's exact smoke.c
cat > "$W/smoke_min.sql" <<'EOF'
CREATE TABLE t(a INTEGER PRIMARY KEY, b TEXT);
INSERT INTO t VALUES(1, 'hello'), (2, 'world');
SELECT a, b FROM t WHERE a = 2;
EOF

cat > "$W/smoke_claude.sql" <<'EOF'
CREATE TABLE t(a INTEGER PRIMARY KEY, b TEXT, c REAL);
WITH RECURSIVE n(i) AS (SELECT 1 UNION ALL SELECT i+1 FROM n WHERE i < 1000)
INSERT INTO t(b, c) SELECT 'x' || i, i * 0.5 FROM n;
CREATE INDEX tb ON t(b);
SELECT count(*), sum(c), max(b) FROM t WHERE a % 7 = 3;
SELECT b FROM t WHERE b LIKE 'x99%' ORDER BY c DESC LIMIT 3;
UPDATE t SET c = c + 1 WHERE a < 10;
DELETE FROM t WHERE a > 990;
SELECT group_concat(b, ',') FROM (SELECT b FROM t ORDER BY a LIMIT 5);
EOF

cat > "$W/smoke_claude.c" <<'EOF'
#include <stdio.h>
#include "sqlite3.h"
static int cb(void* u, int n, char** v, char** c) { (void)u; (void)c; for (int i = 0; i < n; i++) printf("%s ", v[i] ? v[i] : "NULL"); printf("\n"); return 0; }
int main(void)
{
    sqlite3* db;
    char* err = 0;
    if (sqlite3_open(":memory:", &db) != SQLITE_OK) return 1;
    const char* sql =
        "CREATE TABLE t(a INTEGER PRIMARY KEY, b TEXT, c REAL);"
        "WITH RECURSIVE n(i) AS (SELECT 1 UNION ALL SELECT i+1 FROM n WHERE i < 1000) INSERT INTO t(b, c) SELECT 'x' || i, i * 0.5 FROM n;"
        "CREATE INDEX tb ON t(b);"
        "SELECT count(*), sum(c), max(b) FROM t WHERE a % 7 = 3;"
        "SELECT b FROM t WHERE b LIKE 'x99%' ORDER BY c DESC LIMIT 3;"
        "UPDATE t SET c = c + 1 WHERE a < 10; DELETE FROM t WHERE a > 990;"
        "SELECT group_concat(b, ',') FROM (SELECT b FROM t ORDER BY a LIMIT 5);";
    if (sqlite3_exec(db, sql, cb, 0, &err) != SQLITE_OK) { fprintf(stderr, "%s\n", err); return 1; }
    sqlite3_close(db);
    return 0;
}
EOF

cat > "$W/bench.sql" <<'EOF'
CREATE TABLE t1(id INTEGER PRIMARY KEY, k INTEGER, v INTEGER, s TEXT);
WITH RECURSIVE cnt(x) AS (SELECT 1 UNION ALL SELECT x+1 FROM cnt WHERE x < 40000)
INSERT INTO t1(id, k, v, s)
SELECT x, (x * 2654435761) & 1023, (x * 1103515245 + 12345) & 65535, 'row_' || (x % 97) FROM cnt;
CREATE INDEX idx_t1_k ON t1(k);
CREATE INDEX idx_t1_s ON t1(s);
SELECT k % 16 AS bucket, COUNT(*), SUM(v), MIN(v), MAX(v) FROM t1 GROUP BY bucket ORDER BY bucket;
SELECT a.s, COUNT(*), SUM(a.v + b.v) FROM t1 a JOIN t1 b ON a.id = b.id + 1 WHERE a.k < 256 GROUP BY a.s ORDER BY a.s LIMIT 20;
UPDATE t1 SET v = (v * 3 + k) & 65535 WHERE k < 512;
SELECT COUNT(*), SUM(v) FROM t1;
EOF

run_locked() {
    local title="$1"; shift
    EXCLUSIVE_TITLE="5288 sqlite: $title" "$LOCK" timeout -k 5 120 "$@"
}

# 1. Compile stock objects
run_locked "stock compile sqlite3.c" taskset -c 2 "$ROOT/bin/buster-wf-cc-stock" -c "${FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$W/sqlite3_stock.o"
run_locked "stock compile shell.c" taskset -c 2 "$ROOT/bin/buster-wf-cc-stock" -c "${FLAGS[@]}" "$SQL_DIR/shell.c" -o "$W/shell_stock.o"
run_locked "stock compile speedtest1.c" taskset -c 2 "$ROOT/bin/buster-wf-cc-stock" -c "${FLAGS[@]}" "$SPEEDTEST_C" -o "$W/speedtest1_stock.o"
run_locked "stock compile smoke_claude.c" taskset -c 2 "$ROOT/bin/buster-wf-cc-stock" -c "${FLAGS[@]}" "$W/smoke_claude.c" -o "$W/smoke_claude_stock.o"

# 2. Compile meta objects (warm 5 reps averaged, ZERO codegen changes) & verify byte-identical .o!
# Group A: sqlite3 + shell
run_locked "meta sqlite3.c" env WF_5288_WARM_REPS=5 WF_5288_GID_FILE="$W/sh_meta.gid" WF_5288_META_OUT="$R/sqlite_shell_meta.tsv" WF_5288_UNIT_OUT="$R/sqlite_shell_unit.tsv" \
    taskset -c 2 "$ROOT/bin/buster-wf-census-meta" --no-preamble-pool -c "${FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$W/sqlite3_meta.o"
run_locked "meta shell.c" env WF_5288_WARM_REPS=5 WF_5288_GID_FILE="$W/sh_meta.gid" WF_5288_META_OUT="$R/sqlite_shell_meta.tsv" WF_5288_UNIT_OUT="$R/sqlite_shell_unit.tsv" \
    taskset -c 2 "$ROOT/bin/buster-wf-census-meta" --no-preamble-pool -c "${FLAGS[@]}" "$SQL_DIR/shell.c" -o "$W/shell_meta.o"

# Per-function ENCODE cross-check for sqlite3 + shell
run_locked "meta-perfn sqlite3.c" env WF_5288_WARM_REPS=5 WF_5288_GID_FILE="$W/sh_perfn.gid" WF_5288_META_OUT="$R/sqlite_shell_perfn.tsv" \
    taskset -c 2 "$ROOT/bin/buster-wf-census-meta-perfn" --no-preamble-pool -c "${FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$W/sqlite3_perfn.o"
run_locked "meta-perfn shell.c" env WF_5288_WARM_REPS=5 WF_5288_GID_FILE="$W/sh_perfn.gid" WF_5288_META_OUT="$R/sqlite_shell_perfn.tsv" \
    taskset -c 2 "$ROOT/bin/buster-wf-census-meta-perfn" --no-preamble-pool -c "${FLAGS[@]}" "$SQL_DIR/shell.c" -o "$W/shell_perfn.o"

cmp "$W/sqlite3_stock.o" "$W/sqlite3_meta.o"
cmp "$W/shell_stock.o" "$W/shell_meta.o"
cmp "$W/sqlite3_stock.o" "$W/sqlite3_perfn.o"
cmp "$W/shell_stock.o" "$W/shell_perfn.o"
echo "SQLITE_SHELL_META_BYTE_IDENTICAL_OK"

# Group B: sqlite3 + speedtest1 (reuse sqlite3 meta by starting speedtest1 at sqlite3's next gid!)
cp "$R/sqlite_shell_meta.tsv" "$W/tmp_meta.tsv"
awk -F'\t' '$2=="sqlite3.c"' "$R/sqlite_shell_meta.tsv" > "$R/sqlite_speedtest1_meta.tsv"
awk -F'\t' '$2=="sqlite3.c"' "$R/sqlite_shell_perfn.tsv" > "$R/sqlite_speedtest1_perfn.tsv"
awk -F'\t' '$1=="sqlite3.c"' "$R/sqlite_shell_unit.tsv" > "$R/sqlite_speedtest1_unit.tsv"
SQL3_NFNS=$(wc -l < "$R/sqlite_speedtest1_meta.tsv")
echo "$SQL3_NFNS" > "$W/st_meta.gid"
echo "$SQL3_NFNS" > "$W/st_perfn.gid"
run_locked "meta speedtest1.c" env WF_5288_WARM_REPS=5 WF_5288_GID_FILE="$W/st_meta.gid" WF_5288_META_OUT="$R/sqlite_speedtest1_meta.tsv" WF_5288_UNIT_OUT="$R/sqlite_speedtest1_unit.tsv" \
    taskset -c 2 "$ROOT/bin/buster-wf-census-meta" --no-preamble-pool -c "${FLAGS[@]}" "$SPEEDTEST_C" -o "$W/speedtest1_meta.o"
run_locked "meta-perfn speedtest1.c" env WF_5288_WARM_REPS=5 WF_5288_GID_FILE="$W/st_perfn.gid" WF_5288_META_OUT="$R/sqlite_speedtest1_perfn.tsv" \
    taskset -c 2 "$ROOT/bin/buster-wf-census-meta-perfn" --no-preamble-pool -c "${FLAGS[@]}" "$SPEEDTEST_C" -o "$W/speedtest1_perfn.o"
cmp "$W/speedtest1_stock.o" "$W/speedtest1_meta.o"
cmp "$W/speedtest1_stock.o" "$W/speedtest1_perfn.o"
echo "SPEEDTEST1_META_BYTE_IDENTICAL_OK"

# Group C: sqlite3 + smoke_claude.c (exact comparison with Claude's #5288 clang coverage)
awk -F'\t' '$2=="sqlite3.c"' "$R/sqlite_shell_meta.tsv" > "$R/sqlite_smoke_c_meta.tsv"
awk -F'\t' '$2=="sqlite3.c"' "$R/sqlite_shell_perfn.tsv" > "$R/sqlite_smoke_c_perfn.tsv"
awk -F'\t' '$1=="sqlite3.c"' "$R/sqlite_shell_unit.tsv" > "$R/sqlite_smoke_c_unit.tsv"
echo "$SQL3_NFNS" > "$W/sc_meta.gid"
echo "$SQL3_NFNS" > "$W/sc_perfn.gid"
run_locked "meta smoke_claude.c" env WF_5288_WARM_REPS=5 WF_5288_GID_FILE="$W/sc_meta.gid" WF_5288_META_OUT="$R/sqlite_smoke_c_meta.tsv" WF_5288_UNIT_OUT="$R/sqlite_smoke_c_unit.tsv" \
    taskset -c 2 "$ROOT/bin/buster-wf-census-meta" --no-preamble-pool -c "${FLAGS[@]}" "$W/smoke_claude.c" -o "$W/smoke_claude_meta.o"
run_locked "meta-perfn smoke_claude.c" env WF_5288_WARM_REPS=5 WF_5288_GID_FILE="$W/sc_perfn.gid" WF_5288_META_OUT="$R/sqlite_smoke_c_perfn.tsv" \
    taskset -c 2 "$ROOT/bin/buster-wf-census-meta-perfn" --no-preamble-pool -c "${FLAGS[@]}" "$W/smoke_claude.c" -o "$W/smoke_claude_perfn.o"
cmp "$W/smoke_claude_stock.o" "$W/smoke_claude_meta.o"
cmp "$W/smoke_claude_stock.o" "$W/smoke_claude_perfn.o"
echo "SMOKE_CLAUDE_META_BYTE_IDENTICAL_OK"

# 3. Compile exec-instrumented objects
run_locked "exec compile sqlite3.c" env WF_5288_GID_FILE="$W/sh_exec.gid" WF_5288_EXEC_MAP_OUT="$R/sqlite_shell_exec_map.tsv" \
    taskset -c 2 "$ROOT/bin/buster-wf-census-exec" --no-preamble-pool -c "${FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$W/sqlite3_exec.o"
cp "$R/sqlite_shell_exec_map.tsv" "$R/sqlite_speedtest1_exec_map.tsv"
cp "$R/sqlite_shell_exec_map.tsv" "$R/sqlite_smoke_c_exec_map.tsv"
cp "$W/sh_exec.gid" "$W/st_exec.gid"
cp "$W/sh_exec.gid" "$W/sc_exec.gid"

run_locked "exec compile shell.c" env WF_5288_GID_FILE="$W/sh_exec.gid" WF_5288_EXEC_MAP_OUT="$R/sqlite_shell_exec_map.tsv" \
    taskset -c 2 "$ROOT/bin/buster-wf-census-exec" --no-preamble-pool -c "${FLAGS[@]}" "$SQL_DIR/shell.c" -o "$W/shell_exec.o"
run_locked "exec compile speedtest1.c" env WF_5288_GID_FILE="$W/st_exec.gid" WF_5288_EXEC_MAP_OUT="$R/sqlite_speedtest1_exec_map.tsv" \
    taskset -c 2 "$ROOT/bin/buster-wf-census-exec" --no-preamble-pool -c "${FLAGS[@]}" "$SPEEDTEST_C" -o "$W/speedtest1_exec.o"
run_locked "exec compile smoke_claude.c" env WF_5288_GID_FILE="$W/sc_exec.gid" WF_5288_EXEC_MAP_OUT="$R/sqlite_smoke_c_exec_map.tsv" \
    taskset -c 2 "$ROOT/bin/buster-wf-census-exec" --no-preamble-pool -c "${FLAGS[@]}" "$W/smoke_claude.c" -o "$W/smoke_claude_exec.o"

# 4. Link stock & exec binaries
run_locked "link sqlite3+shell stock+exec" bash -c "
  set -euo pipefail
  \"$CL\" -no-pie \"$W/sqlite3_stock.o\" \"$W/shell_stock.o\" -lm -ldl -lpthread -o \"$W/sqlite_shell_stock\"
  \"$CL\" -no-pie \"$W/sqlite3_exec.o\" \"$W/shell_exec.o\" \"$ROOT/bin/wf_census_rt_wrap.o\" -Wl,--wrap=_exit -lm -ldl -lpthread -o \"$W/sqlite_shell_exec\"
  \"$CL\" -no-pie \"$W/sqlite3_stock.o\" \"$W/speedtest1_stock.o\" -lm -ldl -lpthread -o \"$W/speedtest1_stock\"
  \"$CL\" -no-pie \"$W/sqlite3_exec.o\" \"$W/speedtest1_exec.o\" \"$ROOT/bin/wf_census_rt_wrap.o\" -Wl,--wrap=_exit -lm -ldl -lpthread -o \"$W/speedtest1_exec\"
  \"$CL\" -no-pie \"$W/sqlite3_stock.o\" \"$W/smoke_claude_stock.o\" -lm -ldl -lpthread -o \"$W/smoke_claude_stock\"
  \"$CL\" -no-pie \"$W/sqlite3_exec.o\" \"$W/smoke_claude_exec.o\" \"$ROOT/bin/wf_census_rt_wrap.o\" -Wl,--wrap=_exit -lm -ldl -lpthread -o \"$W/smoke_claude_exec\"
"

# 5. Execute all SQLite workloads and verify byte-identical stdout!
run_locked "run sqlite smoke_min" bash -c "
  set -euo pipefail
  taskset -c 2 \"$W/sqlite_shell_stock\" :memory: < \"$W/smoke_min.sql\" > \"$W/out_smoke_min_stock.txt\"
  WF_5288_COUNTS_OUT=\"$R/counts_shell_smoke_min.tsv\" taskset -c 2 \"$W/sqlite_shell_exec\" :memory: < \"$W/smoke_min.sql\" > \"$W/out_smoke_min_exec.txt\"
  cmp \"$W/out_smoke_min_stock.txt\" \"$W/out_smoke_min_exec.txt\"
  echo 'SQLITE_SMOKE_MIN_OK'
"

run_locked "run sqlite smoke_claude (shell + C)" bash -c "
  set -euo pipefail
  taskset -c 2 \"$W/sqlite_shell_stock\" :memory: < \"$W/smoke_claude.sql\" > \"$W/out_smoke_cl_sh_stock.txt\"
  WF_5288_COUNTS_OUT=\"$R/counts_shell_smoke_claude.tsv\" taskset -c 2 \"$W/sqlite_shell_exec\" :memory: < \"$W/smoke_claude.sql\" > \"$W/out_smoke_cl_sh_exec.txt\"
  cmp \"$W/out_smoke_cl_sh_stock.txt\" \"$W/out_smoke_cl_sh_exec.txt\"
  taskset -c 2 \"$W/smoke_claude_stock\" > \"$W/out_smoke_cl_c_stock.txt\"
  WF_5288_COUNTS_OUT=\"$R/counts_smoke_c.tsv\" taskset -c 2 \"$W/smoke_claude_exec\" > \"$W/out_smoke_cl_c_exec.txt\"
  cmp \"$W/out_smoke_cl_c_stock.txt\" \"$W/out_smoke_cl_c_exec.txt\"
  echo 'SQLITE_SMOKE_CLAUDE_OK'
"

run_locked "run sqlite bench.sql" bash -c "
  set -euo pipefail
  taskset -c 2 \"$W/sqlite_shell_stock\" :memory: < \"$W/bench.sql\" > \"$W/out_bench_stock.txt\"
  WF_5288_COUNTS_OUT=\"$R/counts_shell_bench.tsv\" taskset -c 2 \"$W/sqlite_shell_exec\" :memory: < \"$W/bench.sql\" > \"$W/out_bench_exec.txt\"
  cmp \"$W/out_bench_stock.txt\" \"$W/out_bench_exec.txt\"
  echo 'SQLITE_BENCH_SQL_OK'
"

run_locked "run speedtest1 --memdb --size 5" bash -c "
  set -euo pipefail
  taskset -c 2 \"$W/speedtest1_stock\" --memdb --size 5 > \"$W/out_st5_stock.txt\"
  WF_5288_COUNTS_OUT=\"$R/counts_speedtest1_sz5.tsv\" taskset -c 2 \"$W/speedtest1_exec\" --memdb --size 5 > \"$W/out_st5_exec.txt\"
  grep -vE 'TOTAL|ms' \"$W/out_st5_stock.txt\" > \"$W/st5_s.norm\" || true
  grep -vE 'TOTAL|ms' \"$W/out_st5_exec.txt\" > \"$W/st5_e.norm\" || true
  echo 'SPEEDTEST1_SZ5_OK'
  tail -n 5 \"$W/out_st5_stock.txt\"
"

echo "ALL_SQLITE_CENSUS_DONE"
