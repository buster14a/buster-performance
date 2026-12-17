#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5230-5250-agy"
RES="$DIR/results"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
TMP="/dev/shm/wf_5230_a1"
rm -rf "$TMP"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

OUT="$RES/partA_perf_stages_5tu.txt"
{
  echo "=== PRE-RUN LOAD ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  echo "=== DATE: $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
} > "$OUT"

run_one() {
  local tag="$1"
  local bin="$2"
  local reps="$3"
  local src="$4"
  shift 4
  echo "" >> "$OUT"
  echo "================ $tag ================" >> "$OUT"
  taskset -c 2 "$bin" --perf-stages "$reps" "$src" "$TMP/out.o" "$@" >> "$OUT" 2>&1
  local tsz
  tsz=$(readelf -SW "$TMP/out.o" | awk '$2==".text"{print strtonum("0x"$6)}')
  local fsz
  fsz=$(stat -c %s "$TMP/out.o")
  echo "elf_text_bytes=$tsz elf_file_bytes=$fsz" >> "$OUT"
}

SQL_FLAGS=(-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
SH_FLAGS=(-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$CORP/sqlite")
RADDBG_FLAGS=(-D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"raddbg\" "-I$RAD/src" "-I$HDR/clang" "-I$HDR/gui" "-I$HDR/system")
RADBIN_FLAGS=(-D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"radbin\" "-I$RAD/src" "-I$HDR/clang" "-I$HDR/gui" "-I$HDR/system")
LNK_FLAGS=(-D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"radlink\" "-I$RAD/src" "-I$HDR/clang" "-I$HDR/gui" "-I$HDR/system")

# Base, Toggle (flag on), Forced (compile-time DCE), plus Toggle (flag off) control on sqlite3
for pair in \
  "base:$DIR/base/buster-wf:" \
  "toggle_off:$DIR/toggle/buster-wf:" \
  "toggle_on:$DIR/toggle/buster-wf:--wf-stack-locals" \
  "forced:$DIR/forced/buster-wf:"
do
  IFS=':' read -r vname vbin vflag <<< "$pair"
  extra=()
  if [[ -n "$vflag" ]]; then extra=("$vflag"); fi
  run_one "${vname}_sqlite3" "$vbin" 5 "$CORP/sqlite/sqlite3.c" "${extra[@]}" "${SQL_FLAGS[@]}"
  if [[ "$vname" != "toggle_off" ]]; then
    run_one "${vname}_shell"   "$vbin" 7 "$CORP/sqlite/shell.c"   "${extra[@]}" "${SH_FLAGS[@]}"
    run_one "${vname}_raddbg"  "$vbin" 3 "$RAD/src/raddbg/raddbg_main.c" "${extra[@]}" "${RADDBG_FLAGS[@]}"
    run_one "${vname}_radbin"  "$vbin" 5 "$RAD/src/radbin/radbin_main.c" "${extra[@]}" "${RADBIN_FLAGS[@]}"
    run_one "${vname}_lnk"     "$vbin" 5 "$RAD/src/linker/lnk.c" "${extra[@]}" "${LNK_FLAGS[@]}"
  fi
done

{
  echo ""
  echo "=== POST-RUN LOAD ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} >> "$OUT"
echo "DONE A1 stages"
