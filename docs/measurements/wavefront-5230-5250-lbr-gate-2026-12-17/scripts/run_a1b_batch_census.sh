#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5230-5250-agy"
RES="$DIR/results"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
TMP="/dev/shm/wf_5230_a1b"
rm -rf "$TMP"
mkdir -p "$TMP/lua" "$TMP/musl"
trap 'rm -rf "$TMP"' EXIT

mapfile -t LUA_FILES < "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
mapfile -t MUSL_FILES < "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"

OUT="$RES/partA_batch_and_census.txt"
{
  echo "=== PRE-RUN LOAD ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} > "$OUT"

LUA_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
  "-I$CORP/libc/musl/arch/x86_64" "-I$CORP/libc/musl/arch/generic" "-I$CORP/musl-generated/obj/src/internal" \
  "-I$CORP/libc/musl/src/include" "-I$CORP/libc/musl/src/internal" "-I$CORP/musl-generated/obj/include" \
  "-I$CORP/libc/musl/include")

for pair in \
  "base:$DIR/base/buster-wf:" \
  "toggle_on:$DIR/toggle/buster-wf:--wf-stack-locals" \
  "forced:$DIR/forced/buster-wf:"
do
  IFS=':' read -r vname vbin vflag <<< "$pair"
  extra=()
  if [[ -n "$vflag" ]]; then extra=("$vflag"); fi

  rm -rf "$TMP/lua"/* "$TMP/musl"/*
  echo "" >> "$OUT"
  echo "================ ${vname}_lua33_batch ================" >> "$OUT"
  taskset -c 2 "$vbin" --bench-batch 5 "${extra[@]}" --out-dir "$TMP/lua" "${LUA_FLAGS[@]}" -- "${LUA_FILES[@]}" >> "$OUT" 2>&1
  python3 -c '
import glob, subprocess
tot = 0
fsz = 0
for f in sorted(glob.glob("'"$TMP"'/lua/*.o")):
    import os
    fsz += os.path.getsize(f)
    out = subprocess.check_output(["readelf", "-SW", f], text=True)
    for line in out.splitlines():
        ps = line.split()
        if len(ps) > 6 and ps[1] == ".text":
            tot += int(ps[5], 16)
print(f"lua33_sum_elf_text_bytes={tot} lua33_sum_elf_file_bytes={fsz}")
' >> "$OUT"

  echo "" >> "$OUT"
  echo "================ ${vname}_musl1336_batch ================" >> "$OUT"
  taskset -c 2 "$vbin" --bench-batch 3 "${extra[@]}" --out-dir "$TMP/musl" "${MUSL_FLAGS[@]}" -- "${MUSL_FILES[@]}" >> "$OUT" 2>&1
  python3 -c '
import glob, subprocess, os
tot = 0
fsz = 0
for f in sorted(glob.glob("'"$TMP"'/musl/*.o")):
    fsz += os.path.getsize(f)
    out = subprocess.check_output(["readelf", "-SW", f], text=True)
    for line in out.splitlines():
        ps = line.split()
        if len(ps) > 6 and ps[1] == ".text":
            tot += int(ps[5], 16)
print(f"musl1336_sum_elf_text_bytes={tot} musl1336_sum_elf_file_bytes={fsz}")
' >> "$OUT"
done

echo "" >> "$OUT"
echo "================ CENSUS (body_toks across all 7 corpora) ================" >> "$OUT"
SQL_FLAGS=(-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
SH_FLAGS=(-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$CORP/sqlite")
RADDBG_FLAGS=(-D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"raddbg\" "-I$RAD/src" "-I$HDR/clang" "-I$HDR/gui" "-I$HDR/system")
RADBIN_FLAGS=(-D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"radbin\" "-I$RAD/src" "-I$HDR/clang" "-I$HDR/gui" "-I$HDR/system")
LNK_FLAGS=(-D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"radlink\" "-I$RAD/src" "-I$HDR/clang" "-I$HDR/gui" "-I$HDR/system")

for c in sqlite3 shell raddbg radbin lnk lua33 musl1336; do
  echo "--- census: $c ---" >> "$OUT"
  case "$c" in
    sqlite3)  taskset -c 2 "$DIR/base/buster-wf" --census --no-write -c "${SQL_FLAGS[@]}" "$CORP/sqlite/sqlite3.c" | grep -E "^(summary:|===)" >> "$OUT" ;;
    shell)    taskset -c 2 "$DIR/base/buster-wf" --census --no-write -c "${SH_FLAGS[@]}" "$CORP/sqlite/shell.c" | grep -E "^(summary:|===)" >> "$OUT" ;;
    raddbg)   taskset -c 2 "$DIR/base/buster-wf" --census --no-write -c "${RADDBG_FLAGS[@]}" "$RAD/src/raddbg/raddbg_main.c" | grep -E "^(summary:|===)" >> "$OUT" ;;
    radbin)   taskset -c 2 "$DIR/base/buster-wf" --census --no-write -c "${RADBIN_FLAGS[@]}" "$RAD/src/radbin/radbin_main.c" | grep -E "^(summary:|===)" >> "$OUT" ;;
    lnk)      taskset -c 2 "$DIR/base/buster-wf" --census --no-write -c "${LNK_FLAGS[@]}" "$RAD/src/linker/lnk.c" | grep -E "^(summary:|===)" >> "$OUT" ;;
    lua33)    taskset -c 2 "$DIR/base/buster-wf" --census --no-write -c "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" | grep -E "^(summary:|===)" >> "$OUT" ;;
    musl1336) taskset -c 2 "$DIR/base/buster-wf" --census --no-write -c "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" | grep -E "^(summary:|===)" >> "$OUT" ;;
  esac
done

{
  echo ""
  echo "=== POST-RUN LOAD ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} >> "$OUT"
echo "DONE A1b"
