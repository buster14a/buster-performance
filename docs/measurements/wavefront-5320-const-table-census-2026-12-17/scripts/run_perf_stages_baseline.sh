#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/5320-agy"
WF="$DIR/bin/buster-wf"
CC="$DIR/bin/buster-wf-cc"
WB="$DIR/bin/wf_bench"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
LUA_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"
RES="$DIR/results"
TMP=/dev/shm/wf_5320_perf_$$

mkdir -p "$RES" "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5320
  EXCLUSIVE_TITLE="Wavefront #5320 Step 0 baseline perf-stages"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5320"
)

run_perf_single() {
  local name="$1"; local src="$2"; shift 2
  local out="$RES/perf_stages_${name}.txt"
  echo "=== PERF-STAGES [$name] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    WF="$1"; TMP="$2"; NAME="$3"; SRC="$4"; shift 4
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    taskset -c 2 "$WF" --perf-stages 5 "$SRC" "$TMP/${NAME}.o" "$@"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$WF" "$TMP" "$name" "$src" "$@" 2>&1 | tee "$out"
}

run_perf_single sqlite3 "$CORP/sqlite/sqlite3.c" -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION
run_perf_single shell "$CORP/sqlite/shell.c" -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite"
run_perf_single raddbg "$RAD/src/raddbg/raddbg_main.c" -O0 -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system"
run_perf_single radbin "$RAD/src/radbin/radbin_main.c" -O0 -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radbin"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system"
run_perf_single lnk "$RAD/src/linker/lnk.c" -O0 -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system"

# Cold cycles (perf stat via wf_bench --perf-reps 5) on all 7 corpora, one lock per corpus
run_cold_one() {
  local name="$1"; shift
  echo "--- cold [$name] ---"
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    WB="$1"; shift
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    "$WB" "$@"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$WB" "$@"
}

{
  mkdir -p "$TMP/lua" "$TMP/musl"
  mapfile -t LUA_FILES < "$LUA_LIST"
  mapfile -t MUSL_FILES < "$MUSL_LIST"
  run_cold_one sqlite3 --cpu 2 --reps 7 --perf-reps 5 -- "$CC" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq.o"
  run_cold_one shell --cpu 2 --reps 7 --perf-reps 5 -- "$CC" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$TMP/sh.o"
  run_cold_one raddbg --cpu 2 --reps 7 --perf-reps 5 -- "$CC" -O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/rad.o"
  run_cold_one radbin --cpu 2 --reps 7 --perf-reps 5 -- "$CC" -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radbin"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/radbin/radbin_main.c" -o "$TMP/rb.o"
  run_cold_one lnk --cpu 2 --reps 7 --perf-reps 5 -- "$CC" -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/linker/lnk.c" -o "$TMP/lnk.o"
  run_cold_one lua33 --cpu 2 --reps 7 --perf-reps 5 -C "$TMP/lua" -- "$CC" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}"
  run_cold_one musl1336 --cpu 2 --reps 7 --perf-reps 5 -C "$TMP/musl" -- "$CC" -w -std=c99 -D_XOPEN_SOURCE=700 \
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" \
    -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" \
    -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}"
} 2>&1 | tee "$RES/cold_perf_7.txt"
