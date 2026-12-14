#!/usr/bin/env bash
# usage: guard.sh NEW_BIN OLD_BIN OUTFILE : the issue's guard on generated code (size and run time within 3%)
#   objects of sqlite3.c + shell.c and Lua's units from both compilers; .text sizes; run time of the
#   SQLite CLI on the gates' bench.sql and of Lua's five scripts (11 runs each, medians)
set -uo pipefail
new=$(realpath "$1"); old=$(realpath "$2"); outf=$(realpath -m "$3")
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
L=$HOME/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src
LS=$HOME/buster-fast-bench/wf-m1/lua
CL=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
S=$(mktemp -d /dev/shm/wfguard.XXXXXX)
trap 'rm -rf "$S"' EXIT
SQLF="-w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$C/sqlite"
LF="-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"
cat > "$S/bench.sql" <<'SQL'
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
{
for tag in new old; do
  bin=$new; [ $tag = old ] && bin=$old
  mkdir -p "$S/$tag/lua"
  "$bin" -c $SQLF "$C/sqlite/sqlite3.c" -o "$S/$tag/sql.o"
  "$bin" -c $SQLF "$C/sqlite/shell.c" -o "$S/$tag/sh.o"
  (cd "$S/$tag/lua" && for f in $(ls "$L"/*.c | grep -v luac.c); do "$bin" -c $LF "$f" -o "$(basename "$f" .c).o"; done)
  "$CL" -no-pie "$S/$tag/sql.o" "$S/$tag/sh.o" -lm -ldl -lpthread -o "$S/$tag/sqlite3"
  "$CL" -no-pie "$S/$tag"/lua/*.o -lm -ldl -o "$S/$tag/lua.bin"
  t=$(size -A "$S/$tag/sql.o" "$S/$tag/sh.o" "$S/$tag"/lua/*.o | awk '$1==".text"{s+=$2} END{print s}')
  echo "$tag .text bytes (sqlite3.c, shell.c, Lua): $t"
done
same=0; diff=0
for o in sql.o sh.o $(cd "$S/new/lua" && ls *.o | sed 's|^|lua/|'); do
  if cmp -s "$S/new/$o" "$S/old/$o"; then same=$((same+1)); else diff=$((diff+1)); fi
done
echo "objects identical: $same, differing: $diff"
med() { sort -n | awk '{a[NR]=$1} END{print a[int((NR+1)/2)]}'; }
for tag in new old; do
  r=$(for i in $(seq 11); do s0=$(date +%s%N); taskset -c 2 "$S/$tag/sqlite3" :memory: < "$S/bench.sql" > "$S/$tag.sqlout"; e0=$(date +%s%N); echo $(( (e0-s0)/1000 )); done | med)
  echo "$tag sqlite3 bench.sql median us: $r ($(sha256sum < "$S/$tag.sqlout" | cut -c1-12))"
  for sc in arithmetic calls closures strings tables; do
    r=$(for i in $(seq 11); do s0=$(date +%s%N); taskset -c 2 "$S/$tag/lua.bin" "$LS/$sc.lua" > "$S/$tag.$sc.out"; e0=$(date +%s%N); echo $(( (e0-s0)/1000 )); done | med)
    echo "$tag lua $sc median us: $r ($(sha256sum < "$S/$tag.$sc.out" | cut -c1-12))"
  done
done
} | tee "$outf"
