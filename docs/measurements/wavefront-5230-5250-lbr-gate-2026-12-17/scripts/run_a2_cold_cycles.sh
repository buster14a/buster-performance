#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5230-5250-agy"
RES="$DIR/results"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
TMP="/dev/shm/wf_5230_cold_perf"
rm -rf "$TMP"
mkdir -p "$TMP/lua" "$TMP/musl"
trap 'rm -rf "$TMP"' EXIT

mapfile -t LUA_FILES < "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
mapfile -t MUSL_FILES < "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"

OUT="$RES/partA_cold_perf_7corpora.txt"
{
  echo "=== PRE-RUN LOAD ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} > "$OUT"

run_perf_core() {
  local tag="$1"
  local wd="$2"
  shift 2
  echo "--- $tag (core) ---" >> "$OUT"
  (cd "$wd" && taskset -c 2 perf stat -r 7 -e cycles,cycles:u,instructions:u,branch-misses:u -- "$@" 2>&1) >> "$OUT"
}

run_perf_fe() {
  local tag="$1"
  local wd="$2"
  shift 2
  echo "--- $tag (fe) ---" >> "$OUT"
  (cd "$wd" && taskset -c 2 perf stat -r 5 -e ic_cache_fill_l2:u,op_cache_hit_miss.op_cache_miss:u,r1000001a0:u,r100001ea0:u -- "$@" 2>&1) >> "$OUT"
}

for pair in \
  "base:$DIR/base/buster-wf-cc-p0:" \
  "toggle_on:$DIR/toggle/buster-wf-cc-p0:--wf-stack-locals" \
  "forced:$DIR/forced/buster-wf-cc-p0:"
do
  IFS=':' read -r vn vb vf <<< "$pair"
  fa=()
  [[ -n "$vf" ]] && fa=("$vf")

  run_perf_core "${vn}_sqlite3" "$TMP" "$vb" "${fa[@]}" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq.o"
  run_perf_core "${vn}_shell"   "$TMP" "$vb" "${fa[@]}" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$TMP/sh.o"
  run_perf_core "${vn}_raddbg"  "$TMP" "$vb" "${fa[@]}" -O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"raddbg\" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/rad.o"
  run_perf_core "${vn}_radbin"  "$TMP" "$vb" "${fa[@]}" -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"radbin\" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/radbin/radbin_main.c" -o "$TMP/rb.o"
  run_perf_core "${vn}_lnk"     "$TMP" "$vb" "${fa[@]}" -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"radlink\" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/linker/lnk.c" -o "$TMP/lnk.o"
  run_perf_core "${vn}_lua33"   "$TMP/lua" "$vb" "${fa[@]}" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}"
  run_perf_core "${vn}_musl1336" "$TMP/musl" "$vb" "${fa[@]}" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
      -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" \
      -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" \
      -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}"

  if [[ "$vn" != "forced" ]]; then
    run_perf_fe "${vn}_lua33" "$TMP/lua" "$vb" "${fa[@]}" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}"
    run_perf_fe "${vn}_musl1336" "$TMP/musl" "$vb" "${fa[@]}" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
      -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" \
      -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/libc/musl-generated/obj/include" \
      -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}"
  fi

  echo "=== TEXT SIZES ($vn) ===" >> "$OUT"
  for f in sq.o sh.o rad.o rb.o lnk.o; do
    ts=$(objdump -h "$TMP/$f" | awk '$2==".text"{print strtonum("0x"$3)}')
    fs=$(stat -c %s "$TMP/$f")
    echo "${vn}_${f}: text_bytes=${ts} file_bytes=${fs}" >> "$OUT"
  done
  python3 -c '
import glob, subprocess, os
for d in ["lua", "musl"]:
    tot = 0; fsz = 0
    for f in sorted(glob.glob(f"'"$TMP"'/{d}/*.o")):
        fsz += os.path.getsize(f)
        out = subprocess.check_output(["objdump", "-h", f], text=True)
        for line in out.splitlines():
            ps = line.split()
            if len(ps) > 3 and ps[1] == ".text":
                tot += int(ps[2], 16)
    print(f"'"$vn"'_{d}: text_bytes={tot} file_bytes={fsz}")
' >> "$OUT"
done

{
  echo ""
  echo "=== POST-RUN LOAD ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} >> "$OUT"
echo "DONE cold perf"
