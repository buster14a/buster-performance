#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/census-5483-v35c-post7f17-map"
SRC="$WORK/src"
BIN="$WORK/bin"
RAW="$WORK/raw"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$WORK/corpora/rad/raddebugger"
HDR="$WORK/corpora/rad/headers"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
TMP="/dev/shm/v35c_w1_$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

{
  echo "=== PRE-RUN LOAD $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} > "$RAW/w1_stages_load.txt"

# 1. Exact input ELF section map per symbol via wf_cc.o
"$CLANG" -O3 -gline-tables-only -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
  -I"$SRC/src" -c "$SRC/tools/wavefront/wf_cc.c" -o "$TMP/wf_cc.o"
readelf -SW "$TMP/wf_cc.o" > "$RAW/wf_cc_o_sections.txt"
readelf -sW "$TMP/wf_cc.o" > "$RAW/wf_cc_o_syms.txt"

# 2. Exact --perf-stages 5 on all 5 single-TU corpora (buster-wf, <=4 HW events/pass, >=99.5% running share)
RADF=(-DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")

{
  echo "=== sqlite3 ==="
  taskset -c 2 "$BIN/buster-wf" --perf-stages 5 "$CORP/sqlite/sqlite3.c" "$TMP/sq.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION
  echo "=== shell ==="
  taskset -c 2 "$BIN/buster-wf" --perf-stages 5 "$CORP/sqlite/shell.c" "$TMP/sh.o" -I"$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION
  echo "=== raddbg ==="
  taskset -c 2 "$BIN/buster-wf" --perf-stages 5 "$RAD/src/raddbg/raddbg_main.c" "$TMP/rad.o" "${RADF[@]}"
  echo "=== radbin ==="
  taskset -c 2 "$BIN/buster-wf" --perf-stages 5 "$RAD/src/radbin/radbin_main.c" "$TMP/rb.o" "${RADF[@]}"
  echo "=== lnk ==="
  taskset -c 2 "$BIN/buster-wf" --perf-stages 5 "$RAD/src/linker/lnk.c" "$TMP/lnk.o" "${RADF[@]}"
} > "$RAW/w1_perf_stages_5tu.txt" 2>&1

# 3. Quick 1s calibration of perf record periods & throttle=0 on buster-wf-cc-g sqlite3 + vmstat thp check
grep -E 'thp_fault_alloc|thp_zero_page_alloc|pgfault' /proc/vmstat > "$RAW/vmstat_check.txt"
CMDFILE="$TMP/sq_cmd.txt"
printf "@dir=%s\n%s\n-O0\n-c\n-DSQLITE_THREADSAFE=0\n-DSQLITE_OMIT_LOAD_EXTENSION\n%s\n-o\n%s\n" \
  "$TMP" "$BIN/buster-wf-cc-g" "$CORP/sqlite/sqlite3.c" "$TMP/sq2.o" > "$CMDFILE"

cal() {
  local tag="$1"; shift
  local df="$TMP/${tag}.data"
  taskset -c 15 perf record -q "$@" -o "$df" -- "$BIN/parrun" 15 2 "$CMDFILE" >/dev/null 2>&1
  local thr wf_s
  thr=$(perf report -D -i "$df" 2>/dev/null | grep -c 'PERF_RECORD_THROTTLE' || true)
  wf_s=$(perf script -i "$df" --comm buster-wf-cc-g 2>/dev/null | wc -l)
  printf "CAL %-16s throttle=%-4d wf_samples=%d\n" "$tag" "$thr" "$wf_s"
  rm -f "$df"
}

cal cyc_u      -e cycles:u -c 100003
cal l1i_gen    -e L1-icache-load-misses:u -c 2003
cal ic_l2      -e ic_cache_fill_l2:u -c 2003
cal oc_miss    -e op_cache_hit_miss.op_cache_miss:u -c 20011
cal bmiss_lbr  -j any,u -e branch-misses:u -c 2003
cal ibs_fetch  --raw-samples -e ibs_fetch/swfilt=1/u -c 20011
cal ibs_op     --raw-samples -e ibs_op/cnt_ctl=1/ -c 20011

{
  echo "=== POST-RUN LOAD $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} >> "$RAW/w1_stages_load.txt"
echo "W1_STAGES_DONE"
