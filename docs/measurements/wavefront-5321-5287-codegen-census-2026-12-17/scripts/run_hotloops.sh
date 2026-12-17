#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/census-5321-5287"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SPEEDTEST="$DIR/corpora/speedtest1.c"
LUA_LIST="$DIR/corpora/lua33.list"
LUA_SCRIPTS="$DIR/corpora/lua_scripts"
SHM="/dev/shm/census-5321-5287/hot"
DUMP_DIR="/dev/shm/census-5321-5287/dumps"

rm -rf "$SHM"
mkdir -p "$SHM/lua_s" "$SHM/lua_p" "$DIR/logs" "$DIR/results"

# Hold 1: Build speedtest1 (stock vs census verified byte-identical)
EXCLUSIVE_OWNER="agy-5321-5287" \
EXCLUSIVE_TITLE="Build speedtest1 + verify SHA-256" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5321" \
~/buster-fast-bench/exclusive.sh timeout -k 5 60 bash -c '
  set -euo pipefail
  DIR="$1"; CLANG="$2"; CORP="$3"; ST="$4"; SHM="$5"; DUMP="$6"
  F=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_ENABLE_RTREE -I"$CORP/sqlite")
  taskset -c 2 "$DIR/bin/buster-wf-cc-stock" "${F[@]}" "$CORP/sqlite/sqlite3.c" -o "$SHM/sqlite3_s.o"
  taskset -c 2 "$DIR/bin/buster-wf-cc-census" --census-dump "$DUMP/sqlite3_st.wfm" "${F[@]}" "$CORP/sqlite/sqlite3.c" -o "$SHM/sqlite3_p.o"
  cmp -s "$SHM/sqlite3_s.o" "$SHM/sqlite3_p.o"
  echo "BYTE_IDENTICAL sqlite3_st sha256=$(sha256sum "$SHM/sqlite3_p.o" | awk "{print \$1}")"
  taskset -c 2 "$DIR/bin/buster-wf-cc-stock" "${F[@]}" "$ST" -o "$SHM/speedtest1.o"
  taskset -c 2 "$CLANG" -no-pie "$SHM/sqlite3_s.o" "$SHM/speedtest1.o" -lm -ldl -lpthread -o "$SHM/speedtest1"
' _ "$DIR" "$CLANG" "$CORP" "$SPEEDTEST" "$SHM" "$DUMP_DIR" | tee "$DIR/logs/hot_speedtest1_build.log"

# Hold 2: perf stat on speedtest1 --size 15 --memdb (verify 100.00% running share)
EXCLUSIVE_OWNER="agy-5321-5287" \
EXCLUSIVE_TITLE="perf stat speedtest1 --size 15 --memdb" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5321" \
~/buster-fast-bench/exclusive.sh timeout -k 5 60 bash -c '
  set -euo pipefail
  SHM="$1"; LOG="$2"
  { echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$LOG/hot_st_stat.meta"
  taskset -c 2 perf stat -j -o "$LOG/hot_st.perf.json" -e cycles:u,instructions:u,branches:u,branch-misses:u \
    "$SHM/speedtest1" --size 15 --memdb > "$LOG/hot_st.out"
  { echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$LOG/hot_st_stat.meta"
' _ "$SHM" "$DIR/logs" 2> "$DIR/logs/hot_st_stat.err"

# Hold 3: perf record on speedtest1 --size 15 --memdb
EXCLUSIVE_OWNER="agy-5321-5287" \
EXCLUSIVE_TITLE="perf record speedtest1 hot loops" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5321" \
~/buster-fast-bench/exclusive.sh timeout -k 5 60 bash -c '
  set -euo pipefail
  SHM="$1"; LOG="$2"
  taskset -c 2 perf record -e cycles:u -F 8000 -o "$SHM/st.perf.data" -- "$SHM/speedtest1" --size 15 --memdb >/dev/null
  perf report -i "$SHM/st.perf.data" --stdio --no-children --percent-limit 0.5 > "$LOG/hot_st_report.txt"
  perf script -i "$SHM/st.perf.data" | awk '\''{
    per = 1;
    for (i = 2; i <= NF; i++) {
      if ($i == "cycles:u:") { per = $(i - 1) + 0; break; }
    }
    if (per <= 0) per = 1;
    for (i = 1; i <= NF; i++) {
      p = index($i, "+0x");
      if (p > 1) {
        sym = substr($i, 1, p - 1); off = substr($i, p + 3); sub(/[^0-9a-fA-F].*$/, "", off);
        if (sym != "" && off != "") cnt[sym " " off] += per;
        break;
      } else if (p == 1 && i > 1) {
        sym = $(i - 1); off = substr($i, 4); sub(/[^0-9a-fA-F].*$/, "", off);
        if (sym != "" && off != "") cnt[sym " " off] += per;
        break;
      }
    }
  } END { for (k in cnt) printf "%s %.0f\n", k, cnt[k]; }'\'' > "$LOG/hot_st_ips.tsv"
  awk '\''$1 == "sqlite3VdbeExec"'\'' "$LOG/hot_st_ips.tsv" > "$LOG/hot_st_vdbe_ips.tsv"
  test -s "$LOG/hot_st_ips.tsv"
  rm -f "$SHM/st.perf.data"
' _ "$SHM" "$DIR/logs" 2> "$DIR/logs/hot_st_rec.err"

# Hold 4: Build Lua 5.4.8 binary (from stock + verified identical to census)
EXCLUSIVE_OWNER="agy-5321-5287" \
EXCLUSIVE_TITLE="Build Lua 5.4.8 binary for hot-loop perf" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5321" \
~/buster-fast-bench/exclusive.sh timeout -k 5 60 bash -c '
  set -euo pipefail
  DIR="$1"; CLANG="$2"; LUA_LIST="$3"; SHM="$4"
  mapfile -t LFILES < "$LUA_LIST"
  (cd "$SHM/lua_s" && taskset -c 2 "$DIR/bin/buster-wf-cc-stock" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LFILES[@]}")
  taskset -c 2 "$CLANG" -no-pie "$SHM/lua_s"/*.o -lm -ldl -o "$SHM/lua_bin"
' _ "$DIR" "$CLANG" "$LUA_LIST" "$SHM" 2> "$DIR/logs/hot_lua_build.err"

cat > "$SHM/lua_suite.lua" <<EOF
for rep = 1, 400 do
  for _, name in ipairs({"arithmetic", "calls", "closures", "strings", "tables"}) do
    dofile("$LUA_SCRIPTS/" .. name .. ".lua")
  end
end
EOF

# Hold 5: perf stat on Lua 5-script suite (verify 100.00% running share)
EXCLUSIVE_OWNER="agy-5321-5287" \
EXCLUSIVE_TITLE="perf stat Lua 5-script suite x400" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5321" \
~/buster-fast-bench/exclusive.sh timeout -k 5 60 bash -c '
  set -euo pipefail
  SHM="$1"; LOG="$2"
  { echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$LOG/hot_lua_stat.meta"
  taskset -c 2 perf stat -j -o "$LOG/hot_lua.perf.json" -e cycles:u,instructions:u,branches:u,branch-misses:u \
    "$SHM/lua_bin" "$SHM/lua_suite.lua" > /dev/null
  { echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$LOG/hot_lua_stat.meta"
' _ "$SHM" "$DIR/logs" 2> "$DIR/logs/hot_lua_stat.err"

# Hold 6: perf record on Lua 5-script suite (and lvm.c hot loop)
EXCLUSIVE_OWNER="agy-5321-5287" \
EXCLUSIVE_TITLE="perf record Lua hot loops (lvm.c)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5321" \
~/buster-fast-bench/exclusive.sh timeout -k 5 60 bash -c '
  set -euo pipefail
  SHM="$1"; LOG="$2"
  taskset -c 2 perf record -e cycles:u -F 8000 -o "$SHM/lua.perf.data" -- "$SHM/lua_bin" "$SHM/lua_suite.lua" >/dev/null
  perf report -i "$SHM/lua.perf.data" --stdio --no-children --percent-limit 0.5 > "$LOG/hot_lua_report.txt"
  perf script -i "$SHM/lua.perf.data" | awk '\''{
    per = 1;
    for (i = 2; i <= NF; i++) {
      if ($i == "cycles:u:") { per = $(i - 1) + 0; break; }
    }
    if (per <= 0) per = 1;
    for (i = 1; i <= NF; i++) {
      p = index($i, "+0x");
      if (p > 1) {
        sym = substr($i, 1, p - 1); off = substr($i, p + 3); sub(/[^0-9a-fA-F].*$/, "", off);
        if (sym != "" && off != "") cnt[sym " " off] += per;
        break;
      } else if (p == 1 && i > 1) {
        sym = $(i - 1); off = substr($i, 4); sub(/[^0-9a-fA-F].*$/, "", off);
        if (sym != "" && off != "") cnt[sym " " off] += per;
        break;
      }
    }
  } END { for (k in cnt) printf "%s %.0f\n", k, cnt[k]; }'\'' > "$LOG/hot_lua_ips.tsv"
  awk '\''$1 == "luaV_execute"'\'' "$LOG/hot_lua_ips.tsv" > "$LOG/hot_lua_lvm_ips.tsv"
  test -s "$LOG/hot_lua_ips.tsv"
  rm -f "$SHM/lua.perf.data"
' _ "$SHM" "$DIR/logs" 2> "$DIR/logs/hot_lua_rec.err"

# Verify 100.00% perf running share on both hot-loop workloads
for w in hot_st hot_lua; do
  PJSON="$DIR/logs/${w}.perf.json"
  grep -o '"pcnt-running" : [0-9.]*' "$PJSON" | awk -v w="$w" '
    { if ($3 + 0 < 100.0) { printf("FAIL perf running share %s: %s\n", w, $3) > "/dev/stderr"; exit 1 } n++ }
    END { if (n < 4) { printf("FAIL perf event count %s: %d\n", w, n) > "/dev/stderr"; exit 1 } printf("PERF_OK %s events=%d min_running=100.00%%\n", w, n) }
  ' | tee "$DIR/logs/${w}.verify"
done

# Hold 7: Join perf IPs with exact WFC1 mop-stream census for sqlite3_st and lua (whole + hot interpreter fn)
EXCLUSIVE_OWNER="agy-5321-5287" \
EXCLUSIVE_TITLE="Analyze hot-loop perf IP joins (sqlite3_st + lua)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5321" \
~/buster-fast-bench/exclusive.sh timeout -k 5 60 bash -c '
  set -euo pipefail
  DIR="$1"; DUMP="$2"
  echo "=== IP TSV line counts ==="
  wc -l "$DIR/logs/hot_st_ips.tsv" "$DIR/logs/hot_st_vdbe_ips.tsv" "$DIR/logs/hot_lua_ips.tsv" "$DIR/logs/hot_lua_lvm_ips.tsv"
  taskset -c 2 "$DIR/bin/wf_census_analyze" sqlite3_st "$DUMP/sqlite3_st.wfm" "$DIR/results" --perf-ips "$DIR/logs/hot_st_ips.tsv"
  taskset -c 2 "$DIR/bin/wf_census_analyze" sqlite3_vdbe "$DUMP/sqlite3_st.wfm" "$DIR/results" --perf-ips "$DIR/logs/hot_st_vdbe_ips.tsv"
  taskset -c 2 "$DIR/bin/wf_census_analyze" lua_hot "$DUMP/lua.wfm" "$DIR/results" --perf-ips "$DIR/logs/hot_lua_ips.tsv"
  taskset -c 2 "$DIR/bin/wf_census_analyze" lua_vexec "$DUMP/lua.wfm" "$DIR/results" --perf-ips "$DIR/logs/hot_lua_lvm_ips.tsv"
' _ "$DIR" "$DUMP_DIR" | tee "$DIR/logs/hot_analyze.out"

rm -rf "$SHM"
