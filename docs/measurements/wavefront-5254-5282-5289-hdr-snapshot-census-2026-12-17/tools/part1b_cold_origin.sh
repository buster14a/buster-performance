#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/census-5254-5282-5289"
PROBE="$DIR/bin/buster-wf-cc-hdr-probe"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$DIR/corpora/rad/raddebugger"
HDR="$DIR/corpora/rad/headers"
LUA_LIST="$DIR/corpora/lua33.list"
MUSL_LIST="$DIR/corpora/musl1336.list"
RES="$DIR/results"
TMP="/dev/shm/wf_5254_1b_$$"

mkdir -p "$RES" "$TMP/single" "$TMP/lua" "$TMP/musl"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5254-census
  EXCLUSIVE_TITLE="Wavefront #5254/#5282/#5289 Part 1B cold origin PMU (CPU 2)"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5254"
)

RAD_COMMON=(-O0 -c -w -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
  -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -nostdinc
  -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16"
  -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")

MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
  -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal"
  -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include"
  -I"$CORP/libc/musl/include")

LUA_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)

LOG="$RES/cold_origin_run.log"
rm -f "$LOG" "$RES/cold_origin_single.tsv" "$RES/cold_origin_lua33.tsv" "$RES/cold_origin_musl1336.tsv"

run_cold_origin_single() {
  local name="$1"; local reps="$2"; shift 2
  echo "=== COLD ORIGIN PMU [$name, $reps reps] ===" | tee -a "$LOG"
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    PROBE="$1"; TMP="$2"; NAME="$3"; REPS="$4"; OUT="$5"; shift 5
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    taskset -c 2 "$PROBE" "$@" -o "$TMP/single/${NAME}_cp.o"
    for r in $(seq 1 "$REPS"); do
      taskset -c 2 "$PROBE" --probe-perf "$OUT" --probe-label "$NAME" "$@" -o "$TMP/single/${NAME}_cp.o"
    done
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$PROBE" "$TMP" "$name" "$reps" "$RES/cold_origin_single.tsv" "$@" 2>&1 | tee -a "$LOG"
}

run_cold_origin_single empty_intx 15 -c "$DIR/empty_intx.c"
run_cold_origin_single stdio_main 15 -c "$DIR/stdio_main.c"
run_cold_origin_single sqlite3 11 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c"
run_cold_origin_single shell 11 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c"
run_cold_origin_single raddbg 9 "${RAD_COMMON[@]}" -DBUILD_CLI=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' "$RAD/src/raddbg/raddbg_main.c"
run_cold_origin_single radbin 11 "${RAD_COMMON[@]}" -DBUILD_CLI=1 -DBUILD_TITLE_STRING_LITERAL='"radbin"' "$RAD/src/radbin/radbin_main.c"
run_cold_origin_single lnk 11 "${RAD_COMMON[@]}" -DBUILD_CLI=1 -DBUILD_TITLE_STRING_LITERAL='"radlink"' "$RAD/src/linker/lnk.c"

echo "=== COLD ORIGIN PMU [lua33 per-process 1 warm + 3 sweeps] ===" | tee -a "$LOG"
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  PROBE="$1"; TMP="$2"; LIST="$3"; OUT="$4"
  mapfile -t FILES < "$LIST"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
  for f in "${FILES[@]}"; do
    b=$(basename "$f" .c)
    taskset -c 2 "$PROBE" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$f" -o "$TMP/lua/${b}.o"
  done
  for sw in 1 2 3; do
    for f in "${FILES[@]}"; do
      b=$(basename "$f" .c)
      taskset -c 2 "$PROBE" --probe-perf "$OUT" --probe-label "$b" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$f" -o "$TMP/lua/${b}.o"
    done
  done
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$PROBE" "$TMP" "$LUA_LIST" "$RES/cold_origin_lua33.tsv" 2>&1 | tee -a "$LOG"

echo "=== COLD ORIGIN PMU [musl1336 per-process 1 warm + 1 full sweep] ===" | tee -a "$LOG"
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  PROBE="$1"; TMP="$2"; LIST="$3"; OUT="$4"; CORP="$5"
  mapfile -t FILES < "$LIST"
  FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal"
    -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include"
    -I"$CORP/libc/musl/include")
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
  for f in "${FILES[@]}"; do
    b=$(basename "$f" .c)
    taskset -c 2 "$PROBE" "${FLAGS[@]}" -c "$f" -o "$TMP/musl/${b}.o"
  done
  for f in "${FILES[@]}"; do
    b=$(basename "$f" .c)
    taskset -c 2 "$PROBE" --probe-perf "$OUT" --probe-label "$b" "${FLAGS[@]}" -c "$f" -o "$TMP/musl/${b}.o"
  done
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$PROBE" "$TMP" "$MUSL_LIST" "$RES/cold_origin_musl1336.tsv" "$CORP" 2>&1 | tee -a "$LOG"

echo "=== STOCK COLD DIRECT PERF STAT [musl1336_batch pool vs nopool, full 1336 args] ===" | tee -a "$LOG"
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  STOCK="$1"; TMP="$2"; LIST="$3"; CORP="$4"
  mapfile -t FILES < "$LIST"
  FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal"
    -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include"
    -I"$CORP/libc/musl/include")
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  cd "$TMP/musl"
  echo "--- musl1336_batch_pool (perf stat -r 5) ---"
  taskset -c 2 perf stat -r 5 -e cycles:u,cycles:k,instructions:u,minor-faults -- "$STOCK" "${FLAGS[@]}" -c "${FILES[@]}"
  echo "--- musl1336_batch_nopool (perf stat -r 5) ---"
  taskset -c 2 perf stat -r 5 -e cycles:u,cycles:k,instructions:u,minor-faults -- "$STOCK" --no-preamble-pool "${FLAGS[@]}" -c "${FILES[@]}"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$DIR/bin/buster-wf-cc" "$TMP" "$MUSL_LIST" "$CORP" 2>&1 | tee -a "$RES/musl1336_batch_perfstat.txt"

echo "PART 1B COMPLETE."
