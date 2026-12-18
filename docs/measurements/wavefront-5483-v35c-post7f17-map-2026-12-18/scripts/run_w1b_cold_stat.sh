#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/census-5483-v35c-post7f17-map"
BIN="$WORK/bin"
RAW="$WORK/raw/w1_stat"
mkdir -p "$RAW"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$WORK/corpora/rad/raddebugger"
HDR="$WORK/corpora/rad/headers"
mapfile -t LUA_FILES < "$WORK/corpora/lua33.list"
mapfile -t MUSL_FILES < "$WORK/corpora/musl1336.list"
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSLF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)

TMP="/dev/shm/v35c_w1b_$$"
mkdir -p "$TMP/lua" "$TMP/musl"
trap 'rm -rf "$TMP"' EXIT
printf '#include <stdio.h>\nint main(void){printf("hi\\n");return 0;}\n' > "$TMP/hello.c"

{
  echo "=== PRE-RUN LOAD $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} > "$RAW/load.txt"

# Recalibrate ic_l2, ibs_fetch, ibs_op for strict THROTTLE=0
CMDFILE="$TMP/sq_cmd.txt"
printf "@dir=%s\n%s\n-O0\n-c\n-DSQLITE_THREADSAFE=0\n-DSQLITE_OMIT_LOAD_EXTENSION\n%s\n-o\n%s\n" \
  "$TMP" "$BIN/buster-wf-cc-g" "$CORP/sqlite/sqlite3.c" "$TMP/sq_cal.o" > "$CMDFILE"
cal2() {
  local tag="$1"; shift
  local df="$TMP/${tag}.data"
  taskset -c 15 perf record -q "$@" -o "$df" -- "$BIN/parrun" 15 2 "$CMDFILE" >/dev/null 2>&1
  local thr wf_s
  thr=$(perf report -D -i "$df" 2>/dev/null | grep -c 'PERF_RECORD_THROTTLE' || true)
  wf_s=$(perf script -i "$df" --comm buster-wf-cc-g 2>/dev/null | wc -l)
  printf "CAL2 %-18s throttle=%-4d wf_samples=%d\n" "$tag" "$thr" "$wf_s"
  rm -f "$df"
}
cal2 ic_l2_8k     -e ic_cache_fill_l2:u -c 8009
cal2 ibs_f_80k    --raw-samples -e ibs_fetch/swfilt=1/u -c 80021
cal2 ibs_f_120k   --raw-samples -e ibs_fetch/swfilt=1/u -c 120011
cal2 ibs_o_100k   --raw-samples -e ibs_op/cnt_ctl=1/ -c 100003
cal2 ibs_o_160k   --raw-samples -e ibs_op/cnt_ctl=1/ -c 160001

# Uninstrumented perf stat -j (<=4 HW events/pass, 100.00% running share verified!) + wall + vmstat thp_fault_alloc
run_corpus() {
  local name="$1"
  local rundir="$2"
  local reps="$3"
  shift 3
  local cmdf="$TMP/cmd_${name}.txt"
  { echo "@dir=$rundir"; echo "$BIN/buster-wf-cc-g"; printf '%s\n' "$@"; } > "$cmdf"
  # Warmup
  (cd "$rundir" && taskset -c 2 "$BIN/buster-wf-cc-g" "$@")
  # Wall time (median) via parrun (N=1, CPU 2)
  PARRUN_THP=on taskset -c 15 "$BIN/parrun" "$reps" 2 "$cmdf" > "$RAW/${name}_wall_on.txt"
  # Pass A: Core + Kernel (4 HW/SW events: cycles:u, cycles:k, instructions:u, branch-misses:u; plus minor-faults SW)
  (cd "$rundir" && taskset -c 2 perf stat -j -r "$reps" -e cycles:u,cycles:k,instructions:u,branch-misses:u,minor-faults -o "$RAW/${name}_passA.json" -- "$BIN/buster-wf-cc-g" "$@")
  # Pass B: Frontend / L1I / OC / Stalls (4 HW events)
  (cd "$rundir" && taskset -c 2 perf stat -j -r "$reps" -e ic_cache_fill_l2:u,op_cache_hit_miss.op_cache_miss:u,r1000001a0:u,r100001ea0:u -o "$RAW/${name}_passB.json" -- "$BIN/buster-wf-cc-g" "$@")
  # Pass C: Generic L1I + L1D + dTLB (4 HW events)
  (cd "$rundir" && taskset -c 2 perf stat -j -r "$reps" -e L1-icache-load-misses:u,L1-dcache-load-misses:u,dTLB-load-misses:u,dTLB-store-misses:u -o "$RAW/${name}_passC.json" -- "$BIN/buster-wf-cc-g" "$@")
  # Exact /proc/vmstat thp_fault_alloc delta over 5 sequential runs
  local v0 v1
  v0=$(awk '/^(thp_fault_alloc|thp_zero_page_alloc|pgfault) /{printf "%s=%s ", $1, $2}' /proc/vmstat)
  for _ in 1 2 3 4 5; do
    (cd "$rundir" && taskset -c 2 "$BIN/buster-wf-cc-g" "$@")
  done
  v1=$(awk '/^(thp_fault_alloc|thp_zero_page_alloc|pgfault) /{printf "%s=%s ", $1, $2}' /proc/vmstat)
  printf "corpus=%s reps=5 before=[%s] after=[%s]\n" "$name" "$v0" "$v1" > "$RAW/${name}_vmstat.txt"
}

run_corpus sqlite3   "$TMP"      11 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq.o"
run_corpus shell     "$TMP"      11 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$TMP/sh.o"
run_corpus raddbg    "$TMP"       7 "${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/rad.o"
run_corpus radbin    "$TMP"       9 "${RADF[@]}" "$RAD/src/radbin/radbin_main.c" -o "$TMP/rb.o"
run_corpus lnk       "$TMP"       9 "${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$TMP/lnk.o"
run_corpus lua33     "$TMP/lua"  11 "${LUAF[@]}" "${LUA_FILES[@]}"
run_corpus musl1336  "$TMP/musl"  7 "${MUSLF[@]}" "${MUSL_FILES[@]}"
run_corpus stdio_med "$TMP"      25 -O0 -c "$TMP/hello.c" -o "$TMP/hello.o"

# Verify 100.00% running share across EVERY JSON file
python3 - <<'PY'
import glob, json, os, sys
raw = os.path.expanduser("~/buster-fast-bench/census-5483-v35c-post7f17-map/raw/w1_stat")
bad = 0
cnt = 0
for p in sorted(glob.glob(f"{raw}/*_pass*.json")):
    with open(p) as f:
        for line in f:
            line = line.strip()
            if not line: continue
            obj = json.loads(line)
            if "pcnt-running" in obj:
                cnt += 1
                if float(obj["pcnt-running"]) != 100.0:
                    print(f"MUX_FAIL {os.path.basename(p)}: {obj}", file=sys.stderr)
                    bad += 1
print(f"JSON_RUNNING_SHARE_CHECK: checked={cnt} bad={bad}")
if bad: sys.exit(1)
PY

{
  echo "=== POST-RUN LOAD $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} >> "$RAW/load.txt"
echo "W1B_COLD_STAT_DONE"
