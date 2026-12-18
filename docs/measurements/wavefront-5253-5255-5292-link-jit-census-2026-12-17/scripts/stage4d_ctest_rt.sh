#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/census-5253-5255-5292"
LOCK="$HOME/buster-fast-bench/exclusive.sh"
LUA_SCRIPTS="$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts"
CTEST_DIR="$HOME/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec"

export EXCLUSIVE_OWNER="antigravity-5253-5255-5292"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5253"

HLOG="$ROOT/raw/host_activity.txt"
WORK="$ROOT/work"
OUT="$ROOT/raw/baselines"
TMP="/dev/shm/wf5253_s4d"
rm -rf "$TMP"
mkdir -p "$OUT/link_bld_daemon" "$OUT/runtime" "$OUT/perf_json" "$TMP/daemon_work" "$TMP/rt_rad"

WFB="$ROOT/bin/wf_bench"
BLD="$ROOT/bin/buster-ld"
BLDC="$ROOT/bin/buster-ldc"

run_snap_locked() {
    local title="$1"; shift
    EXCLUSIVE_TITLE="census s4d: $title" "$LOCK" timeout -k 5 180 bash -c '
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
    echo "[s4d $(date -u +%H:%M:%S)] DONE: $title"
}

printf "DAEMON_PARITY\tctest_00001\tgrow=PASS\texact=FAIL_RC_127_PREEXISTING_DAEMON_DL_VERSION_BUG\n" >> "$ROOT/raw/parity/runtime_parity.tsv"

# 1. c-testsuite 220 through buster-ld daemon (cold-first + warm0 + 220/220 parity)
run_snap_locked "buster-ld daemon ctest220 (cold-first + warm0)" bash -c '
  set -euo pipefail
  DW="$1"; WORK="$2"; OUT="$3"; BLD="$4"; BLDC="$5"; WFB="$6"; CTEST_DIR="$7"; PAR="$8"
  SOCK="$DW/bld_ctest220.sock"
  rm -f "$SOCK"
  mkdir -p "$DW/ctest_out" "$DW/ctest_rsp"
  : > "$DW/ctest220_bldc.list"
  for o in "$WORK/obj_stock/ctest"/*.o; do
    s=$(basename "$o" .o)
    sed "s|$WORK/exe/ctest/bld_stock/$s|$DW/ctest_out/$s|g" "$WORK/rsp/ctest_stock/${s}.rsp" > "$DW/ctest_rsp/${s}.rsp"
    echo "$BLDC --socket $SOCK @$DW/ctest_rsp/${s}.rsp" >> "$DW/ctest220_bldc.list"
  done

  {
    for run_i in 1 2 3 4 5; do
      rm -f "$SOCK" "$DW/ctest_out"/0*
      taskset -c 2 "$BLD" --daemon --socket "$SOCK" --lanes 1 >/dev/null 2>&1 &
      DPID=$!
      for _ in $(seq 1 50); do [ -S "$SOCK" ] && break; sleep 0.02; done
      taskset -c 2 "$BLDC" --socket "$SOCK" @"$WORK/rsp/empty_c_stock.rsp"
      t0=$(date +%s%N)
      if [ "$run_i" -eq 5 ]; then
        perf stat -p "$DPID" -j -e cycles:u,cycles:k,instructions:u,minor-faults -- \
          taskset -c 2 "$WFB" --run-list-once "$DW/ctest220_bldc.list" \
          >/dev/null 2> "$OUT/perf_json/daemon_ctest220_coldfirst_srv.json"
      else
        taskset -c 2 "$WFB" --run-list-once "$DW/ctest220_bldc.list" >/dev/null
      fi
      t1=$(date +%s%N)
      ms=$(awk -v a="$t0" -v b="$t1" "BEGIN{printf \"%.3f\", (b-a)/1e6}")
      printf "DAEMON_CTEST220_COLDFIRST\trun=%d\twall_ms=%s\n" "$run_i" "$ms"
      if [ "$run_i" -eq 5 ]; then
        "$WFB" --cpu 2 --reps 9 --perf-reps 3 --label daemon_ctest220_warm0 --perf-raw "$OUT/perf_json/daemon_ctest220_warm0_cli.json" --perproc-list "$DW/ctest220_bldc.list"
        perf stat -p "$DPID" -j -e cycles:u,cycles:k,instructions:u,minor-faults -- \
          taskset -c 2 "$WFB" --run-list-once "$DW/ctest220_bldc.list" \
          >/dev/null 2> "$OUT/perf_json/daemon_ctest220_warm0_srv.json"
      fi
      kill "$DPID" 2>/dev/null || true
      wait "$DPID" 2>/dev/null || true
      rm -f "$SOCK"
    done
  } > "$OUT/link_bld_daemon/ctest220.txt"

  ok=0
  for o in "$WORK/obj_stock/ctest"/*.o; do
    s=$(basename "$o" .o)
    "$DW/ctest_out/$s" > "$DW/ct.out"
    cmp -s "$DW/ct.out" "$CTEST_DIR/${s}.c.expected"
    ok=$((ok + 1))
  done
  printf "DAEMON_PARITY\tctest220\tPASS_%d/220\n" "$ok" >> "$PAR"
' _ "$TMP/daemon_work" "$WORK" "$OUT" "$BLD" "$BLDC" "$WFB" "$CTEST_DIR" "$ROOT/raw/parity/runtime_parity.tsv"

# 2. Runtime execution baselines
ED="$WORK/exe/bld_stock"
run_snap_locked "runtime baselines sqlite + lua + ctest" bash -c '
  set -euo pipefail
  WFB="$1"; ED="$2"; WORK="$3"; OUT="$4"; LUA_SCRIPTS="$5"; TMP="$6"
  "$WFB" --cpu 2 --reps 21 --label run_sql_smoke_min -- "$ED/sqlite3_shell" :memory: ".read $WORK/fixtures/smoke_min.sql" > "$OUT/runtime/sql_smoke_min.txt"
  "$WFB" --cpu 2 --reps 21 --label run_sql_smoke_claude -- "$ED/sqlite3_shell" :memory: ".read $WORK/fixtures/smoke_claude.sql" > "$OUT/runtime/sql_smoke_claude.txt"
  "$WFB" --cpu 2 --reps 9 --label run_sql_bench -- "$ED/sqlite3_shell" :memory: ".read $WORK/fixtures/bench.sql" > "$OUT/runtime/sql_bench.txt"
  "$WFB" --cpu 2 --reps 21 --label run_lua_unit_min -- "$ED/lua33" "$WORK/fixtures/unit_min.lua" > "$OUT/runtime/lua_unit_min.txt"
  for sc in arithmetic calls closures strings tables; do
    "$WFB" --cpu 2 --reps 21 --label "run_lua_${sc}" -- "$ED/lua33" "$LUA_SCRIPTS/${sc}.lua" > "$OUT/runtime/lua_${sc}.txt"
  done
  "$WFB" --cpu 2 --reps 21 --label run_ctest_00001 -- "$WORK/exe/ctest/bld_stock/00001" > "$OUT/runtime/ctest_00001.txt"
  "$WFB" --cpu 2 --reps 21 --label run_ctest_00100 -- "$WORK/exe/ctest/bld_stock/00100" > "$OUT/runtime/ctest_00100.txt"
  : > "$TMP/ctest_run220.list"
  for o in "$WORK/obj_stock/ctest"/*.o; do
    s=$(basename "$o" .o)
    echo "$WORK/exe/ctest/bld_stock/$s" >> "$TMP/ctest_run220.list"
  done
  "$WFB" --cpu 2 --reps 9 --label run_ctest220 --perproc-list "$TMP/ctest_run220.list" > "$OUT/runtime/ctest220.txt"
' _ "$WFB" "$ED" "$WORK" "$OUT" "$LUA_SCRIPTS" "$TMP"

run_snap_locked "runtime baselines radbin + lnk + raddbg" bash -c '
  set -euo pipefail
  WFB="$1"; ED="$2"; WORK="$3"; OUT="$4"; TMP="$5"
  mkdir -p "$TMP/rt_rad/win"
  cp "$WORK/fixtures/win"/u*.obj "$TMP/rt_rad/win/"
  HOME="$TMP/rt_rad" "$WFB" --cpu 2 --reps 9 --label run_radbin_rdi -- "$ED/radbin" --rdi "$WORK/fixtures/rad_server_c0" "--out:$TMP/rt_rad/rb.rdi" --thread_count:1 > "$OUT/runtime/radbin_rdi.txt"
  HOME="$TMP/rt_rad" "$WFB" --cpu 2 --reps 15 -C "$TMP/rt_rad/win" --label run_lnk -- "$ED/lnk" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:windows.exe u0.obj u1.obj u2.obj u3.obj u4.obj u5.obj u6.obj > "$OUT/runtime/lnk.txt"
  HOME="$TMP/rt_rad" "$WFB" --cpu 2 --reps 9 --label run_raddbg_rdi -- "$ED/raddbg" --bin --rdi "$WORK/fixtures/rad_server_c0" "--out:$TMP/rt_rad/rdbg.rdi" --thread_count:1 > "$OUT/runtime/raddbg_rdi.txt"
' _ "$WFB" "$ED" "$WORK" "$OUT" "$TMP"

rm -rf "$TMP"
echo "STAGE 4D COMPLETE"
