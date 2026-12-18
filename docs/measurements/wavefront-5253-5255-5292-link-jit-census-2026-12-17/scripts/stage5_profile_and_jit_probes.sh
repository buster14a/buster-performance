#!/usr/bin/env bash
# Stage 5: Measurement C — buster-ld internal stage breakdown (--time + perf record cycles:u,cycles:k
# with PERF_RECORD_THROTTLE == 0 verification) AND #5255 dlopen/dlsym + memfd_create/fexecve probes.
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/census-5253-5255-5292"
LOCK="$HOME/buster-fast-bench/exclusive.sh"
export EXCLUSIVE_OWNER="antigravity-5253-5255-5292"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5255"

HLOG="$ROOT/raw/host_activity.txt"
WORK="$ROOT/work"
OUT="$ROOT/raw/stage5_profile"
TMP="/dev/shm/wf5255_prof"
rm -rf "$OUT" "$TMP"
mkdir -p "$OUT"/{bld_time,perf_record,jit_probes} "$TMP"

BLD="$ROOT/bin/buster-ld"
PROBE="$ROOT/bin/wf_5255_probe"
WDB="$ROOT/bin/wf_daemon_bench"

run_snap_locked() {
    local title="$1"; shift
    EXCLUSIVE_TITLE="census s5 profile: $title" "$LOCK" timeout -k 5 180 bash -c '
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
    echo "[s5 $(date -u +%H:%M:%S)] DONE: $title"
}

# 1. buster-ld --time (11 runs each) on empties + ctest_00001 + ctest_00100
run_snap_locked "buster-ld --time empties + ctest1" bash -c '
  set -euo pipefail
  BLD="$1"; WORK="$2"; OUT="$3"
  for w in empty_c empty_sqlite empty_rad empty_raddbg; do
    : > "$OUT/bld_time/${w}.txt"
    for ((i=0;i<11;i++)); do
      taskset -c 2 "$BLD" --time @"$WORK/rsp/${w}_stock.rsp" 2>> "$OUT/bld_time/${w}.txt"
    done
  done
  for c in 00001 00100; do
    : > "$OUT/bld_time/ctest_${c}.txt"
    for ((i=0;i<11;i++)); do
      taskset -c 2 "$BLD" --time @"$WORK/rsp/ctest_stock/${c}.rsp" 2>> "$OUT/bld_time/ctest_${c}.txt"
    done
  done
' _ "$BLD" "$WORK" "$OUT"

# 2. perf record -c 50000 -e cycles:u,cycles:k (fixed period => PERF_RECORD_THROTTLE == 0!)
: > "$OUT/perf_record/throttle_check.tsv"
for spec in \
    "empty_c:$WORK/rsp/empty_c_stock.rsp:100" \
    "ctest_00001:$WORK/rsp/ctest_stock/00001.rsp:100" \
    "sqlite3_shell:$WORK/rsp/sqlite3_shell_stock.rsp:40" \
    "sqlite3_shell_5292:$WORK/rsp/sqlite3_shell_5292.rsp:40" \
    "lua33:$WORK/rsp/lua33_stock.rsp:40" \
    "radbin:$WORK/rsp/radbin_stock.rsp:40" \
    "lnk:$WORK/rsp/lnk_stock.rsp:40" \
    "raddbg:$WORK/rsp/raddbg_stock.rsp:20" \
    "raddbg_5292:$WORK/rsp/raddbg_5292.rsp:20"; do
    IFS=: read -r nm rsp reps <<< "$spec"
    run_snap_locked "perf record buster-ld $nm (${reps}x)" bash -c '
      set -euo pipefail
      TMP="$1"; OUT="$2"; WDB="$3"; BLD="$4"; NM="$5"; RSP="$6"; REPS="$7"
      PD="$TMP/perf_${NM}.data"
      rm -f "$PD"
      taskset -c 2 perf record -q -o "$PD" -c 50000 -e cycles:u,cycles:k -- \
        "$WDB" --cpu 2 --reps "$REPS" --warmups 0 --label "pr_${NM}" --mode plain -- "$BLD" @"$RSP" >/dev/null
      THROT=$(perf report -i "$PD" -D 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
      LOST=$(perf report -i "$PD" -D 2>/dev/null | grep -c "PERF_RECORD_LOST" || true)
      printf "PERF_THROTTLE_CHECK\t%s\tthrottle=%s\tlost=%s\n" "$NM" "$THROT" "$LOST" >> "$OUT/perf_record/throttle_check.tsv"
      if [ "$THROT" -ne 0 ]; then
        echo "ERROR: PERF_RECORD_THROTTLE=$THROT on $NM" >&2
        exit 1
      fi
      perf report -i "$PD" --stdio --no-children -n -s dso,symbol --percent-limit 0.25 > "$OUT/perf_record/${NM}_report.txt" 2>&1
      rm -f "$PD"
    ' _ "$TMP" "$OUT" "$WDB" "$BLD" "$nm" "$rsp" "$reps"
done

# 3. #5255 dlopen/dlsym + mmap(RW)->mprotect(RX) probes on CPU 2
run_snap_locked "#5255 dlsym + mmap-RX probes" bash -c '
  set -euo pipefail
  PROBE="$1"; CS="$2"; OUT="$3"
  {
    taskset -c 2 "$PROBE" --dlsym "$CS/ext_empty.tsv" --text-bytes 64 --reps 51
    taskset -c 2 "$PROBE" --dlsym "$CS/ext_ctest_00001.tsv" --dlopen libm.so.6 --text-bytes 256 --reps 51
    taskset -c 2 "$PROBE" --dlsym "$CS/ext_ctest_00100.tsv" --dlopen libm.so.6 --text-bytes 4096 --reps 51
    taskset -c 2 "$PROBE" --dlsym "$CS/ext_ctest220_union.tsv" --dlopen libm.so.6 --text-bytes 128434 --reps 51
    taskset -c 2 "$PROBE" --dlsym "$CS/ext_sqlite3_shell.tsv" --dlopen libm.so.6 --text-bytes 2048000 --reps 31
    taskset -c 2 "$PROBE" --dlsym "$CS/ext_lua33.tsv" --dlopen libm.so.6 --text-bytes 560000 --reps 31
    taskset -c 2 "$PROBE" --dlsym "$CS/ext_radbin.tsv" --dlopen libm.so.6 --dlopen libatomic.so.1 --text-bytes 1400000 --reps 31
    taskset -c 2 "$PROBE" --dlsym "$CS/ext_lnk.tsv" --dlopen libm.so.6 --dlopen libatomic.so.1 --text-bytes 2100000 --reps 31
    taskset -c 2 "$PROBE" --dlsym "$CS/ext_raddbg.tsv" --dlopen libm.so.6 --dlopen libatomic.so.1 --dlopen libX11.so.6 --dlopen libXext.so.6 --dlopen libXfixes.so.6 --dlopen libXrandr.so.6 --dlopen libGL.so.1 --dlopen libEGL.so.1 --dlopen libfreetype.so.6 --text-bytes 6000000 --reps 21
  } > "$OUT/jit_probes/dlsym_probes.tsv"
' _ "$PROBE" "$ROOT/raw/census" "$OUT"

# 4. #5255 memfd_create + write + fork + fexecve vs disk fork + execve probes on CPU 2
ED="$WORK/exe/bld_stock"
run_snap_locked "#5255 memfd_create + fexecve vs disk execve probes" bash -c '
  set -euo pipefail
  PROBE="$1"; ED="$2"; WORK="$3"; OUT="$4"; TMP="$5"
  mkdir -p "$TMP/mwin"
  cp "$WORK/fixtures/win"/u*.obj "$TMP/mwin/"
  SQL_MIN="$(cat "$WORK/fixtures/smoke_min.sql")"
  {
    taskset -c 2 "$PROBE" --memfd "$ED/empty_c" --reps 25
    taskset -c 2 "$PROBE" --memfd "$WORK/exe/ctest/bld_stock/00001" --reps 25
    taskset -c 2 "$PROBE" --memfd "$ED/sqlite3_shell" --reps 21 -- :memory: "$SQL_MIN"
    taskset -c 2 "$PROBE" --memfd "$ED/lua33" --reps 21 -- "$WORK/fixtures/unit_min.lua"
    (cd "$TMP/mwin" && HOME="$TMP/mwin" taskset -c 2 "$PROBE" --memfd "$ED/lnk" --reps 15 -- /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:windows.exe u0.obj u1.obj u2.obj u3.obj u4.obj u5.obj u6.obj)
  } > "$OUT/jit_probes/memfd_probes.tsv"
' _ "$PROBE" "$ED" "$WORK" "$OUT" "$TMP"

rm -rf "$TMP"
echo "STAGE 5 COMPLETE"
