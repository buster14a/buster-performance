#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/0c-censuses-agy"
BIN="$DIR/bin"
RES="$DIR/results/4a"
TMP="/dev/shm/wf_0c_4a_callee_$$"
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"

mkdir -p "$RES" "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-0c-censuses
  EXCLUSIVE_TITLE="Wavefront 0C Sub-Census 4A (#5313 raddbg/radbin/lnk memmove direct-caller cycles)"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5313"
)

RAD_DBG_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
RAD_BIN_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radbin"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
RAD_LNK_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")

run_callee_one() {
  local name="$1"; local reps="$2"; shift 2
  echo "=== 4A CALLEE-ORDER MEMMOVE [$name, reps=$reps] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    DIR="$1"; CCG="$2"; TMP="$3"; NAME="$4"; REPS="$5"; shift 5
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
    PCG="$TMP/callee_${NAME}.data"
    taskset -c 2 perf record -q -o "$PCG" -e cycles:u --call-graph dwarf,8192 -c 25013 -- \
      bash -c "for i in \$(seq 1 $REPS); do \"\$@\"; done" _ "$CCG" "$@" -o "$TMP/c_${NAME}.o"
    echo "--- perf report --no-children -S memmove,memcpy -g graph,0.001,callee --show-total-period ---"
    perf report -i "$PCG" --stdio --no-children -S memmove,memcpy -g graph,0.001,callee --show-total-period 2>/dev/null | awk "NR<=220"
    echo "--- perf report --no-children -S memmove,memcpy -g fractal,0.001,callee --show-total-period ---"
    perf report -i "$PCG" --stdio --no-children -S memmove,memcpy -g fractal,0.001,callee --show-total-period 2>/dev/null | awk "NR<=220"
    echo "--- direct caller summary via perf script (100% of memmove samples) ---"
    perf script -i "$PCG" -F period,ip,sym 2>/dev/null | python3 "$DIR/scripts/parse_memmove_cg.py"
    rm -f "$PCG"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$DIR" "$BIN/buster-wf-cc-g" "$TMP" "$name" "$reps" "$@" > "$RES/callee_${name}.txt" 2>&1
  tail -n 28 "$RES/callee_${name}.txt"
}

run_callee_one raddbg 20 "${RAD_DBG_FLAGS[@]}" "$RAD/src/raddbg/raddbg_main.c"
run_callee_one radbin 35 "${RAD_BIN_FLAGS[@]}" "$RAD/src/radbin/radbin_main.c"
run_callee_one lnk    30 "${RAD_LNK_FLAGS[@]}" "$RAD/src/linker/lnk.c"
echo "=== 4A_CALLEE_DONE ==="
