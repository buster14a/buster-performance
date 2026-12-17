#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/0c-censuses-agy"
BIN="$DIR/bin"
RES="$DIR/results/4a"
TMP="/dev/shm/wf_0c_4a_prof_$$"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
LUA_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"

mkdir -p "$RES" "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-0c-censuses
  EXCLUSIVE_TITLE="Wavefront 0C Sub-Census 4A/4D stock Release perf"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5313"
)

SQ_FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
SH_FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite")
RAD_DBG_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
RAD_BIN_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radbin"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
RAD_LNK_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")

run_cg_one() {
  local name="$1"; local reps_flat="$2"; local reps_cg="$3"; shift 3
  echo "=== 4A/4D PROF [$name] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
    set -euo pipefail
    DIR="$1"; CC="$2"; CCG="$3"; TMP="$4"; NAME="$5"; RFLAT="$6"; RCG="$7"; shift 7
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
    echo "--- perf stat -r 10 (stock Release buster-wf-cc) ---"
    taskset -c 2 perf stat -r 10 -e cycles:u,cycles:k,instructions:u,L1-dcache-load-misses:u -- \
      "$CC" "$@" -o "$TMP/ps_${NAME}.o" 2>&1

    PFLAT="$TMP/flat_${NAME}.data"
    taskset -c 2 perf record -q -o "$PFLAT" -e cycles:u -c 25013 -- \
      bash -c "for i in \$(seq 1 $RFLAT); do \"\$@\"; done" _ "$CC" "$@" -o "$TMP/pf_${NAME}.o"
    echo "--- flat perf report cycles:u (stock Release buster-wf-cc, REPS=$RFLAT, top 65) ---"
    perf report -i "$PFLAT" --stdio --no-children --percent-limit 0.02 --sort symbol --show-total-period 2>/dev/null | awk "NR<=85"
    echo "--- flat key symbols ---"
    perf report -i "$PFLAT" --stdio --no-children --percent-limit 0.001 --sort symbol --show-total-period 2>/dev/null \
      | grep -E " (memmove|memcpy|wf_inl_store_body|wf_build_elf|wf_emit_call_full_cold|wf_call_scan_args_slow_cold|wf_expr_call_slow_cold|wf_eval_direct_call_hot|wf_pp_compile_tmpl_cold|wf_pp_compile_tmpl_complex_cold)$" || true
    rm -f "$PFLAT"

    if [ "$RCG" -gt 0 ]; then
      PCG="$TMP/cg_${NAME}.data"
      taskset -c 2 perf record -q -o "$PCG" -e cycles:u --call-graph dwarf,4096 -c 25013 -- \
        bash -c "for i in \$(seq 1 $RCG); do \"\$@\"; done" _ "$CCG" "$@" -o "$TMP/pc_${NAME}.o"
      echo "--- dwarf perf report --no-children (top 30) ---"
      perf report -i "$PCG" --stdio --no-children --percent-limit 0.05 --sort symbol --show-total-period 2>/dev/null | awk "NR<=45"
      echo "--- dwarf perf report --no-children -S memmove,memcpy -g fractal,0.001,caller --show-total-period ---"
      perf report -i "$PCG" --stdio --no-children -S memmove,memcpy -g fractal,0.001,caller --show-total-period 2>/dev/null | awk "NR<=160"
      echo "--- dwarf perf report --no-children -S memmove,memcpy -g graph,0.001,caller --show-total-period ---"
      perf report -i "$PCG" --stdio --no-children -S memmove,memcpy -g graph,0.001,caller --show-total-period 2>/dev/null | awk "NR<=160"
      echo "--- dwarf direct caller summary via perf script ---"
      perf script -i "$PCG" -F period,ip,sym 2>/dev/null | python3 "$DIR/scripts/parse_memmove_cg.py"
      rm -f "$PCG"
    fi
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$DIR" "$BIN/buster-wf-cc" "$BIN/buster-wf-cc-g" "$TMP" "$name" "$reps_flat" "$reps_cg" "$@" > "$RES/prof_${name}.txt" 2>&1
  echo "[done $name]"
}

# already done: run_cg_one raddbg  15 15 "${RAD_DBG_FLAGS[@]}" "$RAD/src/raddbg/raddbg_main.c"
run_cg_one radbin  30 30 "${RAD_BIN_FLAGS[@]}" "$RAD/src/radbin/radbin_main.c"
run_cg_one lnk     25 25 "${RAD_LNK_FLAGS[@]}" "$RAD/src/linker/lnk.c"
run_cg_one sqlite3 30 0  "${SQ_FLAGS[@]}" "$CORP/sqlite/sqlite3.c"
run_cg_one shell   40 0  "${SH_FLAGS[@]}" "$CORP/sqlite/shell.c"

echo "=== 4A/4D PROF [lua33] ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  CC="$1"; TMP="$2"; LIST="$3"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/lua_p"
  cd "$TMP/lua_p"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
  echo "--- perf stat -r 10 (stock Release buster-wf-cc) ---"
  taskset -c 2 perf stat -r 10 -e cycles:u,cycles:k,instructions:u,L1-dcache-load-misses:u -- \
    "$CC" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}" 2>&1
  PFLAT="$TMP/flat_lua33.data"
  taskset -c 2 perf record -q -o "$PFLAT" -e cycles:u -c 25013 -- \
    bash -c "for i in \$(seq 1 20); do \"\$@\"; done" _ "$CC" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}"
  echo "--- flat perf report cycles:u (REPS=20, top 65) ---"
  perf report -i "$PFLAT" --stdio --no-children --percent-limit 0.02 --sort symbol --show-total-period 2>/dev/null | awk "NR<=85"
  echo "--- flat key symbols ---"
  perf report -i "$PFLAT" --stdio --no-children --percent-limit 0.001 --sort symbol --show-total-period 2>/dev/null \
    | grep -E " (memmove|memcpy|wf_emit_call_full_cold|wf_call_scan_args_slow_cold|wf_expr_call_slow_cold|wf_eval_direct_call_hot|wf_pp_compile_tmpl_cold|wf_pp_compile_tmpl_complex_cold)$" || true
  rm -f "$PFLAT"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$BIN/buster-wf-cc" "$TMP" "$LUA_LIST" > "$RES/prof_lua33.txt" 2>&1
echo "[done lua33]"

echo "=== 4A/4D PROF [musl1336] ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  CC="$1"; TMP="$2"; LIST="$3"; CORP="$4"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/musl_p"
  cd "$TMP/musl_p"
  FLAGS=(-w -std=c99 -D_XOPEN_SOURCE=700
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal"
    -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include"
    -I"$CORP/libc/musl/include")
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
  echo "--- perf stat -r 5 (stock Release buster-wf-cc) ---"
  taskset -c 2 perf stat -r 5 -e cycles:u,cycles:k,instructions:u,L1-dcache-load-misses:u -- \
    "$CC" "${FLAGS[@]}" -c "${FILES[@]}" 2>&1
  PFLAT="$TMP/flat_musl1336.data"
  taskset -c 2 perf record -q -o "$PFLAT" -e cycles:u -c 25013 -- \
    bash -c "for i in \$(seq 1 10); do \"\$@\"; done" _ "$CC" "${FLAGS[@]}" -c "${FILES[@]}"
  echo "--- flat perf report cycles:u (REPS=10, top 65) ---"
  perf report -i "$PFLAT" --stdio --no-children --percent-limit 0.02 --sort symbol --show-total-period 2>/dev/null | awk "NR<=85"
  echo "--- flat key symbols ---"
  perf report -i "$PFLAT" --stdio --no-children --percent-limit 0.001 --sort symbol --show-total-period 2>/dev/null \
    | grep -E " (memmove|memcpy|wf_emit_call_full_cold|wf_call_scan_args_slow_cold|wf_expr_call_slow_cold|wf_eval_direct_call_hot|wf_pp_compile_tmpl_cold|wf_pp_compile_tmpl_complex_cold)$" || true
  rm -f "$PFLAT"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$BIN/buster-wf-cc" "$TMP" "$MUSL_LIST" "$CORP" > "$RES/prof_musl1336.txt" 2>&1
echo "[done musl1336]"

echo "=== 4A_PROF_ALL_DONE ==="
