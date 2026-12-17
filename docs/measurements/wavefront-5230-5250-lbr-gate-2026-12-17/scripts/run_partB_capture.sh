#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5230-5250-agy"
BIN="$DIR/base/buster-wf-nopie"
PROF="$DIR/prof_partB"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
mapfile -t LUA_FILES < "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"

rm -rf "$PROF"
mkdir -p "$PROF"

{
  echo "=== PRE-RUN LOAD ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} > "$PROF/load.txt"

# Save symbol table of buster-wf-nopie
nm -nS "$BIN" > "$PROF/nm_nopie.txt"
readelf -SW "$BIN" > "$PROF/sections_nopie.txt"

capture_unit() {
  local name="$1"
  shift
  echo "=== Capturing $name ==="
  # B1: LBR on cycles:u (unbiased taken-branch sampling, zero skid on branch PCs)
  taskset -c 2 perf record -q -b -e cycles:u -c 50021 -o "$PROF/${name}_lbr_cyc.data" -- "$@" >/dev/null
  # B2: LBR on ex_ret_brn_misp:u (hardware mispredict event + LBR)
  taskset -c 2 perf record -q -b -e ex_ret_brn_misp:u -c 1009 -o "$PROF/${name}_lbr_misp.data" -- "$@" >/dev/null
  # B3: IBS Op (covers BOTH taken AND not-taken branches with exact IbsOpRip & BrnMisp, zero skid!)
  taskset -c 2 perf record -q --raw-samples -e ibs_op/cnt_ctl=1/ -c 10007 -o "$PROF/${name}_ibs_op.data" -- "$@" >/dev/null
  # B4: IBS Fetch (exact IbsFetchLinAd + IcMiss + FetchOcMiss + Lat, zero skid!)
  taskset -c 2 perf record -q --raw-samples -e ibs_fetch/swfilt=1/u -c 10007 -o "$PROF/${name}_ibs_fetch.data" -- "$@" >/dev/null
  # B5: ic_cache_fill_l2:u and op_cache_hit_miss.op_cache_miss:u
  taskset -c 2 perf record -q -e ic_cache_fill_l2:u -c 503 -o "$PROF/${name}_ic_l2.data" -- "$@" >/dev/null
  taskset -c 2 perf record -q -e op_cache_hit_miss.op_cache_miss:u -c 5003 -o "$PROF/${name}_oc_miss.data" -- "$@" >/dev/null
}

SQL_CMD=("$BIN" --bench-warm 50 "$CORP/sqlite/sqlite3.c" /dev/shm/wf_pb_sq.o -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
RAD_CMD=("$BIN" --bench-warm 15 "$RAD/src/raddbg/raddbg_main.c" /dev/shm/wf_pb_rad.o -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"raddbg\" "-I$RAD/src" "-I$HDR/clang" "-I$HDR/gui" "-I$HDR/system")
LUA_CMD=("$BIN" --bench-batch 40 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -- "${LUA_FILES[@]}")

capture_unit sqlite3 "${SQL_CMD[@]}"
capture_unit raddbg  "${RAD_CMD[@]}"
capture_unit lua33   "${LUA_CMD[@]}"

rm -f /dev/shm/wf_pb_sq.o /dev/shm/wf_pb_rad.o

# Quick check of IBS raw dump format (first 1 sample each)
perf report -D -i "$PROF/sqlite3_ibs_op.data" 2>/dev/null | grep -m 3 -A 12 "ibs_op_ctl" > "$PROF/sample_ibs_op_fmt.txt" || true
perf report -D -i "$PROF/sqlite3_ibs_fetch.data" 2>/dev/null | grep -m 3 -A 8 "ibs_fetch_ctl" > "$PROF/sample_ibs_fetch_fmt.txt" || true

{
  echo "=== POST-RUN LOAD ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} >> "$PROF/load.txt"
ls -lh "$PROF"/*.data
echo "DONE Part B capture"
