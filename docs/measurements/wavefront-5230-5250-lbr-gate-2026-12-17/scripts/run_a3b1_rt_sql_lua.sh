#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5230-5250-agy"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
WB="$DIR/bin/wf_bench"
RES="$DIR/results"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
ST1="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/speedtest1.c"
LUA_SCRIPTS="$HOME/buster-fast-bench/4961-fable52/corpora/lua"
mapfile -t LUA_FILES < "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"

TMP="/dev/shm/wf_5230_rt1"
rm -rf "$TMP"
mkdir -p "$TMP/lua_base" "$TMP/lua_stack" "$TMP/lua_c0" "$TMP/scripts"
trap 'rm -rf "$TMP"' EXIT

B="$DIR/base/buster-wf-cc-p0"
T="$DIR/toggle/buster-wf-cc-p0"

OUT="$RES/partA_runtime_sqlite_lua.txt"
{
  echo "=== PRE-RUN LOAD ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  echo ""
} > "$OUT"

# 1. Build SQLite speedtest1 & sqlite3 CLI for base, stack (--wf-stack-locals), and clang -O0
SQL_F=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_ENABLE_RTREE "-I$CORP/sqlite")
"$B" "${SQL_F[@]}" "$CORP/sqlite/sqlite3.c" -o "$TMP/sq_base.o"
"$T" --wf-stack-locals "${SQL_F[@]}" "$CORP/sqlite/sqlite3.c" -o "$TMP/sq_stack.o"
"$CLANG" -O0 "${SQL_F[@]}" "$CORP/sqlite/sqlite3.c" -o "$TMP/sq_c0.o"

"$B" "${SQL_F[@]}" "$ST1" -o "$TMP/st1_base.o"
"$T" --wf-stack-locals "${SQL_F[@]}" "$ST1" -o "$TMP/st1_stack.o"
"$CLANG" -O0 "${SQL_F[@]}" "$ST1" -o "$TMP/st1_c0.o"

"$B" "${SQL_F[@]}" "$CORP/sqlite/shell.c" -o "$TMP/sh_base.o"
"$T" --wf-stack-locals "${SQL_F[@]}" "$CORP/sqlite/shell.c" -o "$TMP/sh_stack.o"
"$CLANG" -O0 "${SQL_F[@]}" "$CORP/sqlite/shell.c" -o "$TMP/sh_c0.o"

for v in base stack c0; do
  "$CLANG" -no-pie "$TMP/sq_${v}.o" "$TMP/st1_${v}.o" -lm -ldl -lpthread -o "$TMP/speedtest1_${v}"
  "$CLANG" -no-pie "$TMP/sq_${v}.o" "$TMP/sh_${v}.o"  -lm -ldl -lpthread -o "$TMP/sqlite3_${v}"
done

# 2. Build Lua 5.4.8 for base, stack, clang -O0
(cd "$TMP/lua_base"  && "$B" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
(cd "$TMP/lua_stack" && "$T" --wf-stack-locals -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
for f in "${LUA_FILES[@]}"; do
  bn=$(basename "$f" .c)
  "$CLANG" -O0 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$f" -o "$TMP/lua_c0/${bn}.o"
done
"$CLANG" -no-pie "$TMP/lua_base"/*.o  -lm -ldl -o "$TMP/lua_base_exe"
"$CLANG" -no-pie "$TMP/lua_stack"/*.o -lm -ldl -o "$TMP/lua_stack_exe"
"$CLANG" -no-pie "$TMP/lua_c0"/*.o    -lm -ldl -o "$TMP/lua_c0_exe"

# 3. Create SQL smoke tests and scaled Lua benchmarks
cat <<'SQL' > "$TMP/scripts/bench.sql"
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
SQL

cat <<'SQL' > "$TMP/scripts/short.sql"
CREATE TABLE t1(id INTEGER PRIMARY KEY, k INTEGER, v INTEGER, s TEXT);
WITH RECURSIVE cnt(x) AS (SELECT 1 UNION ALL SELECT x+1 FROM cnt WHERE x < 1000)
INSERT INTO t1(id, k, v, s)
SELECT x, (x * 2654435761) & 255, (x * 1103515245 + 12345) & 65535, 'r_' || (x % 31) FROM cnt;
CREATE INDEX idx_k ON t1(k);
SELECT k % 8 AS b, COUNT(*), SUM(v) FROM t1 GROUP BY b ORDER BY b;
SQL

cat <<'LUA' > "$TMP/scripts/arith_heavy.lua"
local x = 0
for i = 1, 2000000 do x = (x*131 + i*i - i//3) % 99991 end
print(x, string.format("%.6f", math.sqrt(x)))
LUA

cat <<'LUA' > "$TMP/scripts/calls_heavy.lua"
local function fib(n) if n < 2 then return n end return fib(n-1) + fib(n-2) end
print(fib(28), pcall(fib, 15))
LUA

cat <<'LUA' > "$TMP/scripts/closures_heavy.lua"
local function make(n) return function(i) n=(n+i)%1000003 return n end end
local f,g=make(5),make(-2)
local s=0
for i = 1, 500000 do s = (s + f(i) + g(i*2)) % 1000003 end
print(s)
LUA

cat <<'LUA' > "$TMP/scripts/tables_heavy.lua"
local t = {}
for i=1,50000 do t[i]=(i*73)%9973 end
table.sort(t)
local s=0
for i=1,50000 do s=(s + t[i]*i) % 1000000007 end
print(s, t[1], t[25000], t[50000])
LUA

cat <<'LUA' > "$TMP/scripts/strings_heavy.lua"
local s = ("a1b22 c333d4444 "):rep(30)
local acc = 0
for i = 1, 400 do
  local r = (s:gsub("(%a)(%d+)", function(x,y) return x:upper()..(y+3) end)):reverse()
  acc = (acc + #r + r:byte((i % #r) + 1)) % 1000003
end
print(acc)
LUA

# 4. Correctness verification
echo "=== CORRECTNESS CHECKS ===" >> "$OUT"
for v in base stack c0; do
  "$TMP/speedtest1_${v}" --size 25 --memdb --verify > "$TMP/st1_${v}.out" 2>&1
  h=$(grep -E "Verification Hash|TOTAL" "$TMP/st1_${v}.out" | tr '\n' ' ' || true)
  echo "speedtest1_${v}: $h" >> "$OUT"
done
h_b=$(grep "Verification Hash:" "$TMP/st1_base.out" | tail -n 1 || true)
h_s=$(grep "Verification Hash:" "$TMP/st1_stack.out" | tail -n 1 || true)
h_c=$(grep "Verification Hash:" "$TMP/st1_c0.out" | tail -n 1 || true)
echo "speedtest1_hash_match: base=[$h_b] stack=[$h_s] c0=[$h_c]" >> "$OUT"
[[ "$h_b" == "$h_s" && "$h_b" == "$h_c" && -n "$h_b" ]]

for q in bench short; do
  "$TMP/sqlite3_base"  :memory: < "$TMP/scripts/${q}.sql" > "$TMP/sql_${q}_base.out"
  "$TMP/sqlite3_stack" :memory: < "$TMP/scripts/${q}.sql" > "$TMP/sql_${q}_stack.out"
  "$TMP/sqlite3_c0"    :memory: < "$TMP/scripts/${q}.sql" > "$TMP/sql_${q}_c0.out"
  cmp -s "$TMP/sql_${q}_base.out" "$TMP/sql_${q}_stack.out" && cmp -s "$TMP/sql_${q}_base.out" "$TMP/sql_${q}_c0.out"
  echo "sqlite3_${q}.sql: byte-equal PASS ($(wc -l < "$TMP/sql_${q}_base.out") lines)" >> "$OUT"
done

for s in arithmetic calls closures strings tables; do
  "$TMP/lua_base_exe"  "$LUA_SCRIPTS/${s}.lua" > "$TMP/l_${s}_b.out"
  "$TMP/lua_stack_exe" "$LUA_SCRIPTS/${s}.lua" > "$TMP/l_${s}_s.out"
  "$TMP/lua_c0_exe"    "$LUA_SCRIPTS/${s}.lua" > "$TMP/l_${s}_c.out"
  cmp -s "$TMP/l_${s}_b.out" "$TMP/l_${s}_s.out" && cmp -s "$TMP/l_${s}_b.out" "$TMP/l_${s}_c.out"
  echo "lua_${s}.lua (short): byte-equal PASS" >> "$OUT"
done

for s in arith_heavy calls_heavy closures_heavy tables_heavy strings_heavy; do
  "$TMP/lua_base_exe"  "$TMP/scripts/${s}.lua" > "$TMP/lh_${s}_b.out"
  "$TMP/lua_stack_exe" "$TMP/scripts/${s}.lua" > "$TMP/lh_${s}_s.out"
  "$TMP/lua_c0_exe"    "$TMP/scripts/${s}.lua" > "$TMP/lh_${s}_c.out"
  cmp -s "$TMP/lh_${s}_b.out" "$TMP/lh_${s}_s.out" && cmp -s "$TMP/lh_${s}_b.out" "$TMP/lh_${s}_c.out"
  echo "lua_${s}.lua (heavy): byte-equal PASS ($(cat "$TMP/lh_${s}_b.out"))" >> "$OUT"
done

# 5. Paired Runtime Timings via wf_bench --pair (base vs stack vs clang -O0)
echo "" >> "$OUT"
echo "=== SQLITE speedtest1 --size 25 --memdb (reps=5) ===" >> "$OUT"
"$WB" --cpu 2 --reps 5 --raw "$RES/raw_rt_speedtest1.raw" --pair -- \
  "st1_base"  "$TMP/speedtest1_base"  --size 25 --memdb ::: \
  "st1_stack" "$TMP/speedtest1_stack" --size 25 --memdb ::: \
  "st1_c0"    "$TMP/speedtest1_c0"    --size 25 --memdb >> "$OUT" 2>&1

echo "" >> "$OUT"
echo "=== SQLITE bench.sql (40K rows, reps=7) ===" >> "$OUT"
"$WB" --cpu 2 --reps 7 --raw "$RES/raw_rt_sql_bench.raw" --pair -- \
  "sql_bench_base"  "$TMP/sqlite3_base"  :memory: ".read $TMP/scripts/bench.sql" ::: \
  "sql_bench_stack" "$TMP/sqlite3_stack" :memory: ".read $TMP/scripts/bench.sql" ::: \
  "sql_bench_c0"    "$TMP/sqlite3_c0"    :memory: ".read $TMP/scripts/bench.sql" >> "$OUT" 2>&1

echo "" >> "$OUT"
echo "=== SQLITE short.sql (1K rows smoke, reps=15) ===" >> "$OUT"
"$WB" --cpu 2 --reps 15 --raw "$RES/raw_rt_sql_short.raw" --pair -- \
  "sql_short_base"  "$TMP/sqlite3_base"  :memory: ".read $TMP/scripts/short.sql" ::: \
  "sql_short_stack" "$TMP/sqlite3_stack" :memory: ".read $TMP/scripts/short.sql" ::: \
  "sql_short_c0"    "$TMP/sqlite3_c0"    :memory: ".read $TMP/scripts/short.sql" >> "$OUT" 2>&1

echo "" >> "$OUT"
echo "=== LUA 5 SHORT GATE SCRIPTS (reps=15) ===" >> "$OUT"
for s in arithmetic calls closures strings tables; do
  echo "--- lua short: $s ---" >> "$OUT"
  "$WB" --cpu 2 --reps 15 --raw "$RES/raw_rt_lua_short_${s}.raw" --pair -- \
    "lua_${s}_base"  "$TMP/lua_base_exe"  "$LUA_SCRIPTS/${s}.lua" ::: \
    "lua_${s}_stack" "$TMP/lua_stack_exe" "$LUA_SCRIPTS/${s}.lua" ::: \
    "lua_${s}_c0"    "$TMP/lua_c0_exe"    "$LUA_SCRIPTS/${s}.lua" >> "$OUT" 2>&1
done

echo "" >> "$OUT"
echo "=== LUA 5 HEAVY LOOP BENCHMARKS (reps=7) ===" >> "$OUT"
for s in arith_heavy calls_heavy closures_heavy tables_heavy strings_heavy; do
  echo "--- lua heavy: $s ---" >> "$OUT"
  "$WB" --cpu 2 --reps 7 --raw "$RES/raw_rt_lua_heavy_${s}.raw" --pair -- \
    "lua_${s}_base"  "$TMP/lua_base_exe"  "$TMP/scripts/${s}.lua" ::: \
    "lua_${s}_stack" "$TMP/lua_stack_exe" "$TMP/scripts/${s}.lua" ::: \
    "lua_${s}_c0"    "$TMP/lua_c0_exe"    "$TMP/scripts/${s}.lua" >> "$OUT" 2>&1
done

{
  echo ""
  echo "=== POST-RUN LOAD ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} >> "$OUT"
echo "DONE rt_sql_lua"
