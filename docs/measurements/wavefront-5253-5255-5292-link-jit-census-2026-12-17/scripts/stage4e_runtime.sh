#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/census-5253-5255-5292"
LOCK="$HOME/buster-fast-bench/exclusive.sh"
LUA_SCRIPTS="$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts"
export EXCLUSIVE_OWNER="antigravity-5253-5255-5292"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5255"

HLOG="$ROOT/raw/host_activity.txt"
WORK="$ROOT/work"
OUT="$ROOT/raw/baselines/runtime"
TMP="/dev/shm/wf5253_s4e"
rm -rf "$TMP" "$OUT"
mkdir -p "$OUT" "$TMP/rt_rad/win"
WFB="$ROOT/bin/wf_bench"
ED="$WORK/exe/bld_stock"

run_snap_locked() {
    local title="$1"; shift
    EXCLUSIVE_TITLE="census s4e runtime: $title" "$LOCK" timeout -k 5 180 bash -c '
      set -euo pipefail
      HLOG="$1"; TITLE="$2"; shift 2
      {
        echo "=== PRE [$TITLE] utc=$(date -u +%FT%TZ) cpu10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?) load=$(cat /proc/loadavg) ==="
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
      } >> "$HLOG"
      set +e
      "$@"
      rc=$?
      set -e
      {
        echo "=== POST [$TITLE] utc=$(date -u +%FT%TZ) load=$(cat /proc/loadavg) rc=$rc ==="
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
      } >> "$HLOG"
      exit "$rc"
    ' _ "$HLOG" "$title" "$@"
    echo "[s4e $(date -u +%H:%M:%S)] DONE: $title"
}

run_snap_locked "runtime sqlite + lua + ctest" bash -c '
  set -euo pipefail
  WFB="$1"; ED="$2"; WORK="$3"; OUT="$4"; LUA_SCRIPTS="$5"; TMP="$6"
  SQL_MIN="$(cat "$WORK/fixtures/smoke_min.sql")"
  SQL_CL="$(cat "$WORK/fixtures/smoke_claude.sql")"
  SQL_BN="$(cat "$WORK/fixtures/bench.sql")"
  "$WFB" --cpu 2 --reps 21 --label run_sql_smoke_min -- "$ED/sqlite3_shell" :memory: "$SQL_MIN" > "$OUT/sql_smoke_min.txt"
  "$WFB" --cpu 2 --reps 21 --label run_sql_smoke_claude -- "$ED/sqlite3_shell" :memory: "$SQL_CL" > "$OUT/sql_smoke_claude.txt"
  "$WFB" --cpu 2 --reps 9 --label run_sql_bench -- "$ED/sqlite3_shell" :memory: "$SQL_BN" > "$OUT/sql_bench.txt"
  "$WFB" --cpu 2 --reps 21 --label run_lua_unit_min -- "$ED/lua33" "$WORK/fixtures/unit_min.lua" > "$OUT/lua_unit_min.txt"
  for sc in arithmetic calls closures strings tables; do
    "$WFB" --cpu 2 --reps 21 --label "run_lua_${sc}" -- "$ED/lua33" "$LUA_SCRIPTS/${sc}.lua" > "$OUT/lua_${sc}.txt"
  done
  "$WFB" --cpu 2 --reps 21 --label run_ctest_00001 -- "$WORK/exe/ctest/bld_stock/00001" > "$OUT/ctest_00001.txt"
  "$WFB" --cpu 2 --reps 21 --label run_ctest_00100 -- "$WORK/exe/ctest/bld_stock/00100" > "$OUT/ctest_00100.txt"
  : > "$TMP/ctest_run220.list"
  for o in "$WORK/obj_stock/ctest"/*.o; do
    s=$(basename "$o" .o)
    echo "$WORK/exe/ctest/bld_stock/$s" >> "$TMP/ctest_run220.list"
  done
  "$WFB" --cpu 2 --reps 9 --label run_ctest220 --perproc-list "$TMP/ctest_run220.list" > "$OUT/ctest220.txt"
' _ "$WFB" "$ED" "$WORK" "$OUT" "$LUA_SCRIPTS" "$TMP"

run_snap_locked "runtime radbin + lnk + raddbg" bash -c '
  set -euo pipefail
  WFB="$1"; ED="$2"; WORK="$3"; OUT="$4"; TMP="$5"
  cp "$WORK/fixtures/win"/u*.obj "$TMP/rt_rad/win/"
  HOME="$TMP/rt_rad" "$WFB" --cpu 2 --reps 9 --label run_radbin_rdi -- "$ED/radbin" --rdi "$WORK/fixtures/rad_server_c0" "--out:$TMP/rt_rad/rb.rdi" --thread_count:1 > "$OUT/radbin_rdi.txt"
  HOME="$TMP/rt_rad" "$WFB" --cpu 2 --reps 15 -C "$TMP/rt_rad/win" --label run_lnk -- "$ED/lnk" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:windows.exe u0.obj u1.obj u2.obj u3.obj u4.obj u5.obj u6.obj > "$OUT/lnk.txt"
  HOME="$TMP/rt_rad" "$WFB" --cpu 2 --reps 9 --label run_raddbg_rdi -- "$ED/raddbg" --bin --rdi "$WORK/fixtures/rad_server_c0" "--out:$TMP/rt_rad/rdbg.rdi" --thread_count:1 > "$OUT/raddbg_rdi.txt"
' _ "$WFB" "$ED" "$WORK" "$OUT" "$TMP"

rm -rf "$TMP"
echo "STAGE 4E COMPLETE"
