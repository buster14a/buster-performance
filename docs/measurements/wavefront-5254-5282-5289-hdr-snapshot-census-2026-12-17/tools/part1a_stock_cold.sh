#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/census-5254-5282-5289"
STOCK="$DIR/bin/buster-wf-cc"
WF="$DIR/bin/buster-wf"
WB="$DIR/bin/wf_bench"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
LUA_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"
RES="$DIR/results"
TMP="/dev/shm/wf_5254_1a_$$"

mkdir -p "$RES" "$TMP/single" "$TMP/lua" "$TMP/musl" "$TMP/hc_stdio" "$TMP/hc_radbin" "$TMP/hc_lua" "$TMP/hc_musl"
trap 'rm -rf "$TMP"' EXIT

printf 'int x;\n' > "$DIR/empty_intx.c"

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5254-census
  EXCLUSIVE_TITLE="Wavefront #5254/#5282/#5289 Part 1A stock cold (CPU 2)"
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

mapfile -t LUA_FILES < "$LUA_LIST"
mapfile -t MUSL_FILES < "$MUSL_LIST"

: > "$TMP/lua33_perproc.list"
: > "$TMP/lua33_hc.list"
for f in "${LUA_FILES[@]}"; do
  b=$(basename "$f" .c)
  echo "$STOCK -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $f -o $TMP/lua/${b}.o" >> "$TMP/lua33_perproc.list"
  echo "$STOCK --hdr-cache $TMP/hc_lua -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $f -o $TMP/lua/${b}.o" >> "$TMP/lua33_hc.list"
done

: > "$TMP/musl1336_perproc.list"
: > "$TMP/musl1336_hc.list"
for f in "${MUSL_FILES[@]}"; do
  b=$(basename "$f" .c)
  echo "$STOCK -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$CORP/libc/musl/arch/x86_64 -I$CORP/libc/musl/arch/generic -I$CORP/musl-generated/obj/src/internal -I$CORP/libc/musl/src/include -I$CORP/libc/musl/src/internal -I$CORP/musl-generated/obj/include -I$CORP/libc/musl/include -c $f -o $TMP/musl/${b}.o" >> "$TMP/musl1336_perproc.list"
  echo "$STOCK --hdr-cache $TMP/hc_musl -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$CORP/libc/musl/arch/x86_64 -I$CORP/libc/musl/arch/generic -I$CORP/musl-generated/obj/src/internal -I$CORP/libc/musl/src/include -I$CORP/libc/musl/src/internal -I$CORP/musl-generated/obj/include -I$CORP/libc/musl/include -c $f -o $TMP/musl/${b}.o" >> "$TMP/musl1336_hc.list"
done

OUT="$RES/stock_cold_wfbench.txt"
rm -f "$OUT"

run_stock_cold() {
  local name="$1"; local reps="$2"; local wdir="$3"; shift 3
  echo "=== STOCK COLD [$name] ===" | tee -a "$OUT"
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    WB="$1"; WDIR="$2"; REPS="$3"; shift 3
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    "$WB" --cpu 2 --reps "$REPS" --perf-reps 5 -C "$WDIR" -- "$@"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$WB" "$wdir" "$reps" "$@" 2>&1 | tee -a "$OUT"
}

run_stock_perproc() {
  local name="$1"; local reps="$2"; local listf="$3"
  echo "=== STOCK COLD PERPROC [$name] ===" | tee -a "$OUT"
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
    set -euo pipefail
    WB="$1"; REPS="$2"; LISTF="$3"
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    "$WB" --cpu 2 --reps "$REPS" --perf-reps 5 --perproc-list "$LISTF"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$WB" "$reps" "$listf" 2>&1 | tee -a "$OUT"
}

run_stock_cold empty_intx 31 "$TMP/single" "$STOCK" -c "$DIR/empty_intx.c" -o "$TMP/single/empty.o"
run_stock_cold stdio_main 31 "$TMP/single" "$STOCK" -c "$DIR/stdio_main.c" -o "$TMP/single/stdio.o"
run_stock_cold sqlite3 15 "$TMP/single" "$STOCK" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/single/sqlite3.o"
run_stock_cold shell 15 "$TMP/single" "$STOCK" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$TMP/single/shell.o"
run_stock_cold raddbg 11 "$TMP/single" "$STOCK" "${RAD_COMMON[@]}" -DBUILD_CLI=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/single/raddbg.o"
run_stock_cold radbin 15 "$TMP/single" "$STOCK" "${RAD_COMMON[@]}" -DBUILD_CLI=1 -DBUILD_TITLE_STRING_LITERAL='"radbin"' "$RAD/src/radbin/radbin_main.c" -o "$TMP/single/radbin.o"
run_stock_cold lnk 15 "$TMP/single" "$STOCK" "${RAD_COMMON[@]}" -DBUILD_CLI=1 -DBUILD_TITLE_STRING_LITERAL='"radlink"' "$RAD/src/linker/lnk.c" -o "$TMP/single/lnk.o"

# Batch Lua & musl (preamble pool ON vs --no-preamble-pool)
run_stock_cold lua33_batch_pool 15 "$TMP/lua" "$STOCK" "${LUA_FLAGS[@]}" -c "${LUA_FILES[@]}"
run_stock_cold lua33_batch_nopool 15 "$TMP/lua" "$STOCK" --no-preamble-pool "${LUA_FLAGS[@]}" -c "${LUA_FILES[@]}"
run_stock_cold musl1336_batch_pool 11 "$TMP/musl" "$STOCK" "${MUSL_FLAGS[@]}" -c "${MUSL_FILES[@]}"
run_stock_cold musl1336_batch_nopool 11 "$TMP/musl" "$STOCK" --no-preamble-pool "${MUSL_FLAGS[@]}" -c "${MUSL_FILES[@]}"

# Per-process Lua & musl
run_stock_perproc lua33_perproc 7 "$TMP/lua33_perproc.list"
run_stock_perproc musl1336_perproc 5 "$TMP/musl1336_perproc.list"

# Stock --hdr-cache warm diagnostic (and cache size check)
echo "=== STOCK --hdr-cache POPULATE + SIZES ===" | tee -a "$OUT"
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  STOCK="$1"; DIR="$2"; TMP="$3"; RAD="$4"; HDR="$5"
  taskset -c 2 "$STOCK" --hdr-cache "$TMP/hc_stdio" -c "$DIR/stdio_main.c" -o "$TMP/single/stdio.o"
  taskset -c 2 "$STOCK" --hdr-cache "$TMP/hc_radbin" -O0 -c -w -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 \
    -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -nostdinc \
    -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" \
    -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system" \
    -DBUILD_CLI=1 -DBUILD_TITLE_STRING_LITERAL='\''"radbin"'\'' "$RAD/src/radbin/radbin_main.c" -o "$TMP/single/radbin.o"
  echo "hc_stdio: files=$(ls "$TMP/hc_stdio" | wc -l) bytes=$(du -sb "$TMP/hc_stdio" | awk "{print \$1}")"
  echo "hc_radbin: files=$(ls "$TMP/hc_radbin" | wc -l) bytes=$(du -sb "$TMP/hc_radbin" | awk "{print \$1}")"
' _ "$STOCK" "$DIR" "$TMP" "$RAD" "$HDR" 2>&1 | tee -a "$OUT"

env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  while IFS= read -r cmd; do taskset -c 2 $cmd; done < "$1"
  while IFS= read -r cmd; do taskset -c 2 $cmd; done < "$2"
  echo "hc_lua_pre: files=$(ls "$3" | wc -l) bytes=$(du -sb "$3" | awk "{print \$1}")"
  echo "hc_musl_pre: files=$(ls "$4" | wc -l) bytes=$(du -sb "$4" | awk "{print \$1}")"
' _ "$TMP/lua33_hc.list" "$TMP/musl1336_hc.list" "$TMP/hc_lua" "$TMP/hc_musl" 2>&1 | tee -a "$OUT"

run_stock_cold stdio_main_hdrcache_warm 31 "$TMP/single" "$STOCK" --hdr-cache "$TMP/hc_stdio" -c "$DIR/stdio_main.c" -o "$TMP/single/stdio.o"
run_stock_cold radbin_hdrcache_warm 11 "$TMP/single" "$STOCK" --hdr-cache "$TMP/hc_radbin" "${RAD_COMMON[@]}" -DBUILD_CLI=1 -DBUILD_TITLE_STRING_LITERAL='"radbin"' "$RAD/src/radbin/radbin_main.c" -o "$TMP/single/radbin.o"
run_stock_perproc lua33_perproc_hdrcache_warm 7 "$TMP/lua33_hc.list"
run_stock_perproc musl1336_perproc_hdrcache_warm 5 "$TMP/musl1336_hc.list"

echo "hc_lua: files=$(ls "$TMP/hc_lua" | wc -l) bytes=$(du -sb "$TMP/hc_lua" | awk '{print $1}')" | tee -a "$OUT"
echo "hc_musl: files=$(ls "$TMP/hc_musl" | wc -l) bytes=$(du -sb "$TMP/hc_musl" | awk '{print $1}')" | tee -a "$OUT"

# Also check stock batch --preamble-stats on Lua 33 and musl 1,336
echo "=== STOCK --preamble-stats ===" | tee -a "$OUT"
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  STOCK="$1"; TMP="$2"; LUA_LIST="$3"; MUSL_LIST="$4"; CORP="$5"
  mapfile -t LUA_FILES < "$LUA_LIST"
  mapfile -t MUSL_FILES < "$MUSL_LIST"
  echo "--- lua33 --preamble-stats ---"
  (cd "$TMP/lua" && taskset -c 2 "$STOCK" --preamble-stats -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
  echo "--- musl1336 --preamble-stats ---"
  (cd "$TMP/musl" && taskset -c 2 "$STOCK" --preamble-stats -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" \
    -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" \
    -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}")
' _ "$STOCK" "$TMP" "$LUA_LIST" "$MUSL_LIST" "$CORP" 2>&1 | tee -a "$OUT"

echo "PART 1A COMPLETE."
