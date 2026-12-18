#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/census-5483-v35c-post7f17-map"
BIN="$WORK/bin"
RAD="$WORK/corpora/rad/raddebugger"
HDR="$WORK/corpora/rad/headers"
TMP="/dev/shm/v35c_cal_$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT
CMDFILE="$TMP/rad_cmd.txt"
cat > "$CMDFILE" <<EOC
@dir=$TMP
$BIN/buster-wf-cc-g
-c
-w
-O0
-mcx16
-DBUILD_DEBUG=1
-D_GNU_SOURCE
-D_USE_MATH_DEFINES
-Dstrdup=_strdup
-Dgnu_printf=printf
-DLNX_WM_ICON=1
-DBUILD_GIT_HASH="5b0d5f6"
-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
-nostdinc
-I$RAD/src
-I$RAD/local
-I$HDR/gui/freetype2
-I$HDR/gui/libpng16
-isystem
$HDR/gui
-isystem
$HDR/clang
-isystem
$HDR/system
$RAD/src/raddbg/raddbg_main.c
-o
$TMP/rad.o
EOC

cal() {
  local tag="$1"; shift
  local df="$TMP/${tag}.data"
  taskset -c 15 perf record -q "$@" -o "$df" -- "$BIN/parrun" 8 2 "$CMDFILE" >/dev/null 2>&1
  local thr wf_s
  thr=$(perf report -D -i "$df" 2>/dev/null | grep -c 'PERF_RECORD_THROTTLE' || true)
  wf_s=$(perf script -i "$df" --comm buster-wf-cc-g 2>/dev/null | wc -l)
  printf "CAL_RAD %-18s throttle=%-4d wf_samples=%d\n" "$tag" "$thr" "$wf_s"
  if [[ "$tag" == "ibs_op_cyc_120k" ]]; then
    perf report -D -i "$df" 2>/dev/null | grep -m 2 -A 10 "ibs_op_ctl" || true
  fi
  rm -f "$df"
}
cal ibs_op_cyc_120k   --raw-samples -e ibs_op// -c 120011
cal ibs_op_ops_400k   --raw-samples -e ibs_op/cnt_ctl=1/ -c 400009
cal ibs_op_ops_600k   --raw-samples -e ibs_op/cnt_ctl=1/ -c 600011
cal ibs_fetch_80k     --raw-samples -e ibs_fetch/swfilt=1/u -c 80021
cal bmiss_lbr_4k      -j any,u -e branch-misses:u -c 4001
cal l1i_gen_4k        -e L1-icache-load-misses:u -c 4001
cal ic_l2_8k          -e ic_cache_fill_l2:u -c 8009
cal dwarf_200k        -e cycles:u -c 200003 --call-graph dwarf,8192
