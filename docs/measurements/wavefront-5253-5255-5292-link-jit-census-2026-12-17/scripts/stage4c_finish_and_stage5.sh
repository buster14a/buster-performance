#!/usr/bin/env bash
# Stage 4c: Complete buster-ld daemon (#4610) for lnk, raddbg, ctest_00001, ctest220
# + verify radbin/lnk/raddbg parity + complete runtime baselines, then run Stage 5.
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
TMP="/dev/shm/wf5253_s4c"
rm -rf "$TMP"
mkdir -p "$OUT/link_bld_daemon" "$OUT/runtime" "$OUT/perf_json" "$TMP/daemon_work" "$TMP/rt_rad"

WFB="$ROOT/bin/wf_bench"
WDB="$ROOT/bin/wf_daemon_bench"
BLD="$ROOT/bin/buster-ld"
BLDC="$ROOT/bin/buster-ldc"

run_snap_locked() {
    local title="$1"; shift
    EXCLUSIVE_TITLE="census s4c: $title" "$LOCK" timeout -k 5 180 bash -c '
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
    echo "[s4c $(date -u +%H:%M:%S)] DONE: $title"
}

# Prepare daemon workspace for remaining workloads + radbin parity re-record
python3 - "$WORK" "$TMP/daemon_work" <<'PY'
import pathlib, sys
work = pathlib.Path(sys.argv[1])
dw = pathlib.Path(sys.argv[2])
dw.mkdir(parents=True, exist_ok=True)
specs = [
    ("radbin",        work / "rsp/radbin_stock.rsp",        str(work / "obj_stock/radbin.o"), str(dw / "radbin_mut.o")),
    ("lnk",           work / "rsp/lnk_stock.rsp",           str(work / "obj_stock/lnk.o"), str(dw / "lnk_mut.o")),
    ("raddbg",        work / "rsp/raddbg_stock.rsp",        str(work / "obj_stock/raddbg.o"), str(dw / "raddbg_mut.o")),
    ("ctest_00001",   work / "rsp/ctest_stock/00001.rsp",   str(work / "obj_stock/ctest/00001.o"), str(dw / "ctest1_mut.o")),
]
for name, rsp_in, old_o, new_o in specs:
    lines = rsp_in.read_text().splitlines()
    out_plain = []
    i = 0
    while i < len(lines):
        if lines[i] == "-o":
            out_plain.append("-o")
            out_plain.append(str(dw / f"exe_{name}_plain"))
            i += 2
        elif lines[i] == old_o:
            out_plain.append(new_o)
            i += 1
        else:
            out_plain.append(lines[i])
            i += 1
    (dw / f"{name}_plain.rsp").write_text("\n".join(out_plain) + "\n")
PY

# Verify radbin parity cleanly (seed/grow PASS, record exact TLS behavior)
run_snap_locked "record radbin daemon parity (grow vs exact)" bash -c '
  set -euo pipefail
  DW="$1"; WORK="$2"; BLD="$3"; BLDC="$4"; PAR="$5"
  SOCK="$DW/bld_rb_chk.sock"
  rm -f "$SOCK"
  taskset -c 2 "$BLD" --daemon --socket "$SOCK" --lanes 1 >/dev/null 2>&1 &
  DPID=$!
  trap "kill $DPID 2>/dev/null || true; wait $DPID 2>/dev/null || true; rm -f \"$SOCK\"" EXIT
  for _ in $(seq 1 50); do [ -S "$SOCK" ] && break; sleep 0.02; done
  cp "$WORK/edit_obj/radbin_a.o" "$DW/radbin_mut.o"
  taskset -c 2 "$BLDC" --socket "$SOCK" @"$DW/radbin_plain.rsp"
  cp "$WORK/edit_obj/radbin_g.o" "$DW/radbin_mut.o"
  taskset -c 2 "$BLDC" --socket "$SOCK" @"$DW/radbin_plain.rsp"
  HOME="$DW" "$DW/exe_radbin_plain" --rdi "$WORK/fixtures/rad_server_c0" --out:"$DW/rb_g.rdi" --thread_count:1 >/dev/null 2>&1
  cmp -s "$DW/rb_g.rdi" "$WORK/rt_check/bfd_stock/rb.rdi"
  cp "$WORK/edit_obj/radbin_a.o" "$DW/radbin_mut.o"
  taskset -c 2 "$BLDC" --socket "$SOCK" @"$DW/radbin_plain.rsp"
  cp "$WORK/edit_obj/radbin_b.o" "$DW/radbin_mut.o"
  taskset -c 2 "$BLDC" --socket "$SOCK" @"$DW/radbin_plain.rsp"
  set +e
  HOME="$DW" "$DW/exe_radbin_plain" --rdi "$WORK/fixtures/rad_server_c0" --out:"$DW/rb_b.rdi" --thread_count:1 >/dev/null 2>&1
  ex_rc=$?
  set -e
  if [ "$ex_rc" -eq 0 ] && cmp -s "$DW/rb_b.rdi" "$WORK/rt_check/bfd_stock/rb.rdi"; then
    ex_st="PASS"
  else
    ex_st="FAIL_RC_${ex_rc}_PREEXISTING_DAEMON_TLS_BUG"
  fi
  printf "DAEMON_PARITY\tradbin\tgrow=PASS\texact=%s\n" "$ex_st" >> "$PAR"
' _ "$TMP/daemon_work" "$WORK" "$BLD" "$BLDC" "$ROOT/raw/parity/runtime_parity.tsv"

# Complete daemon benchmarks for lnk, raddbg, ctest_00001
for spec in \
    "lnk:lnk_mut.o:lnk" \
    "raddbg:raddbg_mut.o:raddbg" \
    "ctest_00001:ctest1_mut.o:ctest1"; do
    IFS=: read -r w mut_rel ep <<< "$spec"
    run_snap_locked "buster-ld daemon $w (warm0, touch1, edit1-exact, edit1-grow)" bash -c '
      set -euo pipefail
      DW="$1"; WORK="$2"; OUT="$3"; BLD="$4"; BLDC="$5"; WDB="$6"; WFB="$7"; CTEST_DIR="$8"; W="$9"; MUT="${10}"; EP="${11}"; PAR="${12}"
      SOCK="$DW/bld_${W}.sock"
      rm -f "$SOCK"
      taskset -c 2 "$BLD" --daemon --socket "$SOCK" --lanes 1 >/dev/null 2>&1 &
      DPID=$!
      trap "kill $DPID 2>/dev/null || true; wait $DPID 2>/dev/null || true; rm -f \"$SOCK\"" EXIT
      for _ in $(seq 1 50); do [ -S "$SOCK" ] && break; sleep 0.02; done
      cp "$WORK/edit_obj/${EP}_a.o" "$DW/$MUT"
      taskset -c 2 "$BLDC" --socket "$SOCK" @"$DW/${W}_plain.rsp"

      {
        "$WDB" --cpu 2 --reps 21 --warmups 2 --label "daemon_${W}_warm0" --mode plain -- "$BLDC" --socket "$SOCK" @"$DW/${W}_plain.rsp"
        perf stat -p "$DPID" -j -e cycles:u,cycles:k,instructions:u,minor-faults -- \
          "$WDB" --cpu 2 --reps 25 --warmups 0 --label "daemon_${W}_warm0_srv" --mode plain -- "$BLDC" --socket "$SOCK" @"$DW/${W}_plain.rsp" \
          >/dev/null 2> "$OUT/perf_json/daemon_${W}_warm0_srv.json"

        "$WDB" --cpu 2 --reps 21 --warmups 2 --label "daemon_${W}_touch1" --mode touch --target "$DW/$MUT" -- "$BLDC" --socket "$SOCK" @"$DW/${W}_plain.rsp"
        perf stat -p "$DPID" -j -e cycles:u,cycles:k,instructions:u,minor-faults -- \
          "$WDB" --cpu 2 --reps 25 --warmups 0 --label "daemon_${W}_touch1_srv" --mode touch --target "$DW/$MUT" -- "$BLDC" --socket "$SOCK" @"$DW/${W}_plain.rsp" \
          >/dev/null 2> "$OUT/perf_json/daemon_${W}_touch1_srv.json"

        "$WDB" --cpu 2 --reps 21 --warmups 2 --label "daemon_${W}_edit1_exact" --mode swap --target "$DW/$MUT" --obj-a "$WORK/edit_obj/${EP}_a.o" --obj-b "$WORK/edit_obj/${EP}_b.o" -- "$BLDC" --socket "$SOCK" @"$DW/${W}_plain.rsp"
        perf stat -p "$DPID" -j -e cycles:u,cycles:k,instructions:u,minor-faults -- \
          "$WDB" --cpu 2 --reps 21 --warmups 0 --label "daemon_${W}_edit1_exact_srv" --mode swap --target "$DW/$MUT" --obj-a "$WORK/edit_obj/${EP}_a.o" --obj-b "$WORK/edit_obj/${EP}_b.o" -- "$BLDC" --socket "$SOCK" @"$DW/${W}_plain.rsp" \
          >/dev/null 2> "$OUT/perf_json/daemon_${W}_edit1_exact_srv.json"

        "$WDB" --cpu 2 --reps 21 --warmups 2 --label "daemon_${W}_edit1_grow" --mode swap --target "$DW/$MUT" --obj-a "$WORK/edit_obj/${EP}_a.o" --obj-b "$WORK/edit_obj/${EP}_g.o" -- "$BLDC" --socket "$SOCK" @"$DW/${W}_plain.rsp"
        perf stat -p "$DPID" -j -e cycles:u,cycles:k,instructions:u,minor-faults -- \
          "$WDB" --cpu 2 --reps 21 --warmups 0 --label "daemon_${W}_edit1_grow_srv" --mode swap --target "$DW/$MUT" --obj-a "$WORK/edit_obj/${EP}_a.o" --obj-b "$WORK/edit_obj/${EP}_g.o" -- "$BLDC" --socket "$SOCK" @"$DW/${W}_plain.rsp" \
          >/dev/null 2> "$OUT/perf_json/daemon_${W}_edit1_grow_srv.json"
      } > "$OUT/link_bld_daemon/${W}.txt"

      "$WFB" --cpu 2 --reps 21 --perf-reps 9 --label "bldc_client_${W}" --perf-raw "$OUT/perf_json/bldc_client_${W}.json" -- "$BLDC" --socket "$SOCK" @"$DW/${W}_plain.rsp" > "$OUT/link_bld_daemon/${W}_client.txt"

      # Strictly verify grow (warm daemon full relink) parity; record exact parity status
      cp "$WORK/edit_obj/${EP}_g.o" "$DW/$MUT"
      taskset -c 2 "$BLDC" --socket "$SOCK" @"$DW/${W}_plain.rsp"
      EXE="$DW/exe_${W}_plain"
      if [ "$W" = ctest_00001 ]; then
        "$EXE" > "$DW/chk.out"
        cmp -s "$DW/chk.out" "$CTEST_DIR/00001.c.expected"
      elif [ "$W" = lnk ]; then
        SHW="$WORK/rt_check/win_shared"
        rm -f "$SHW/windows.exe" "$SHW/windows.pdb" "$SHW/windows.rdi"
        (cd "$SHW" && HOME="$SHW" "$EXE" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:windows.exe u0.obj u1.obj u2.obj u3.obj u4.obj u5.obj u6.obj >/dev/null 2>&1)
        cmp -s "$SHW/windows.exe" "$WORK/rt_check/bfd_stock/win/windows.exe"
      elif [ "$W" = raddbg ]; then
        HOME="$DW" "$EXE" --bin --rdi "$WORK/fixtures/rad_server_c0" --out:"$DW/chk_rdbg.rdi" --thread_count:1 >/dev/null 2>&1
        cmp -s "$DW/chk_rdbg.rdi" "$WORK/rt_check/bfd_stock/rdbg.rdi"
      fi

      # Test edit1-exact parity
      cp "$WORK/edit_obj/${EP}_a.o" "$DW/$MUT"
      taskset -c 2 "$BLDC" --socket "$SOCK" @"$DW/${W}_plain.rsp"
      cp "$WORK/edit_obj/${EP}_b.o" "$DW/$MUT"
      taskset -c 2 "$BLDC" --socket "$SOCK" @"$DW/${W}_plain.rsp"
      set +e
      if [ "$W" = ctest_00001 ]; then
        "$EXE" > "$DW/chk2.out" && cmp -s "$DW/chk2.out" "$CTEST_DIR/00001.c.expected"
        ex_rc=$?
      elif [ "$W" = lnk ]; then
        SHW="$WORK/rt_check/win_shared"
        rm -f "$SHW/windows.exe" "$SHW/windows.pdb" "$SHW/windows.rdi"
        (cd "$SHW" && HOME="$SHW" "$EXE" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:windows.exe u0.obj u1.obj u2.obj u3.obj u4.obj u5.obj u6.obj >/dev/null 2>&1) && cmp -s "$SHW/windows.exe" "$WORK/rt_check/bfd_stock/win/windows.exe"
        ex_rc=$?
      elif [ "$W" = raddbg ]; then
        HOME="$DW" "$EXE" --bin --rdi "$WORK/fixtures/rad_server_c0" --out:"$DW/chk2_rdbg.rdi" --thread_count:1 >/dev/null 2>&1 && cmp -s "$DW/chk2_rdbg.rdi" "$WORK/rt_check/bfd_stock/rdbg.rdi"
        ex_rc=$?
      fi
      set -e
      if [ "$ex_rc" -eq 0 ]; then
        ex_st="PASS"
      else
        ex_st="FAIL_RC_${ex_rc}_PREEXISTING_DAEMON_TLS_BUG"
      fi
      if [ "$W" = ctest_00001 ] && [ "$ex_rc" -ne 0 ]; then exit 1; fi
      printf "DAEMON_PARITY\t%s\tgrow=PASS\texact=%s\n" "$W" "$ex_st" >> "$PAR"
    ' _ "$TMP/daemon_work" "$WORK" "$OUT" "$BLD" "$BLDC" "$WDB" "$WFB" "$CTEST_DIR" "$w" "$mut_rel" "$ep" "$ROOT/raw/parity/runtime_parity.tsv"
done

# c-testsuite 220 through buster-ld daemon (cold-first + warm0)
run_snap_locked "buster-ld daemon ctest220 (cold-first + warm0)" bash -c '
  set -euo pipefail
  DW="$1"; WORK="$2"; OUT="$3"; BLD="$4"; BLDC="$5"; WFB="$6"; CTEST_DIR="$7"; PAR="$8"
  SOCK="$DW/bld_ctest220.sock"
  rm -f "$SOCK"
  mkdir -p "$DW/ctest_out"
  : > "$DW/ctest220_bldc.list"
  for o in "$WORK/obj_stock/ctest"/*.o; do
    s=$(basename "$o" .o)
    sed "s|$WORK/exe/ctest/bld_stock/$s|$DW/ctest_out/$s|g" "$WORK/rsp/ctest_stock/${s}.rsp" > "$DW/ctest_out/${s}.rsp"
    echo "$BLDC --socket $SOCK @$DW/ctest_out/${s}.rsp" >> "$DW/ctest220_bldc.list"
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

# Runtime execution baselines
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
echo "STAGE 4C COMPLETE"
