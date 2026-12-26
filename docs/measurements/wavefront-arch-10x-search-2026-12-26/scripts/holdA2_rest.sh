#!/usr/bin/env bash
# Hold A2 (<40s): Complete remaining 4 corpora of main (d4857bb) + nocache multi-TU + --perf-stages 3
# Uses exact 1,336-file x86_64 musl selector matching wf_corpora.h:329-337!
set -euo pipefail

WORK="$HOME/buster-fast-bench/arch10x-agy"
BIN="$WORK/bin-main"
OUT="$WORK/results/hold1"
IN="$WORK/wavefront-inputs"
CLANG="$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang 2>/dev/null | head -n 1)"
if [ ! -x "$CLANG" ]; then CLANG="$(command -v clang)"; fi
mkdir -p "$OUT" /dev/shm/arch10x-out/lua /dev/shm/arch10x-out/musl

sync; sleep 1
{
    echo "=== BEFORE RECEIPT A2 ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    cat /proc/loadavg
    ps -eo pid,user,pcpu,comm --sort=-pcpu | head -n 10
} > "$OUT/receipt_a2_before.txt"

RAD_DIR="$IN/raddebugger/build"
RAD_FLAGS=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local)
if [ -d "$IN/headers/gui" ]; then
    RAD_FLAGS+=(-I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
else
    for fl in $(pkg-config --cflags freetype2 2>/dev/null || true); do RAD_FLAGS+=("$fl"); done
    RES_DIR=$("$CLANG" -print-resource-dir 2>/dev/null || true)
    [ -n "$RES_DIR" ] && RAD_FLAGS+=(-isystem "$RES_DIR/include")
    [ -d /usr/include/x86_64-linux-gnu ] && RAD_FLAGS+=(-isystem /usr/include/x86_64-linux-gnu)
    RAD_FLAGS+=(-isystem /usr/include)
fi

LUA_FILES=($(find "$IN/lua/src" -maxdepth 1 -name '*.c' ! -name 'luac.c' | sort))
mapfile -t MUSL_FILES < <(python3 -c '
import os, sys
root = sys.argv[1]
seen = set(); out = []
parts = sorted(d for d in os.listdir(root) if os.path.isdir(os.path.join(root, d)))
for pass_x86 in (True, False):
    for p in parts:
        d = os.path.join(root, p, "x86_64") if pass_x86 else os.path.join(root, p)
        if not os.path.isdir(d): continue
        for fn in sorted(os.listdir(d)):
            if fn.endswith(".c") and fn not in seen:
                seen.add(fn); out.append(os.path.join(d, fn))
print("\n".join(out))
' "$IN/corpus/libc/musl/src")

EV_IC="ic_tag_hit_miss.instruction_cache_miss:u"
EV_L2="L1-dcache-load-misses:u"

run_cold_perf() {
    local label="$1" workdir="$2" out_o="$3"
    shift 3
    echo "=== CORPUS $label ===" >> "$OUT/cold_perf_p2.txt"
    (
        cd "$workdir"
        taskset -c 2 "$BIN/buster-wf-cc" "$@" >/dev/null 2>&1
        if [ -f "$out_o" ]; then
            echo "OUT_BYTES=$(stat -c%s "$out_o")" >> "$OUT/cold_perf_p2.txt"
        elif [ -d "$out_o" ]; then
            echo "OUT_BYTES=$(find "$out_o" -name '*.o' -printf '%s\n' | awk '{s+=$1;n++} END{printf "%d FILES=%d",s,n}')" >> "$OUT/cold_perf_p2.txt"
        fi
        echo "--- PASS_A ---" >> "$OUT/cold_perf_p2.txt"
        for r in 1 2 3 4 5; do
            perf stat -x, -a -C 2 -e cycles:u,cycles:k,instructions:u,branches:u -- taskset -c 2 "$BIN/buster-wf-cc" "$@" 2>> "$OUT/cold_perf_p2.txt" >/dev/null
            echo "--- REP_END $r ---" >> "$OUT/cold_perf_p2.txt"
        done
        echo "--- PASS_B ---" >> "$OUT/cold_perf_p2.txt"
        for r in 1 2 3; do
            perf stat -x, -a -C 2 -e "branch-misses:u,$EV_IC,ic_cache_fill_l2:u,$EV_L2" -- taskset -c 2 "$BIN/buster-wf-cc" "$@" 2>> "$OUT/cold_perf_p2.txt" >/dev/null
            echo "--- REP_END $r ---" >> "$OUT/cold_perf_p2.txt"
        done
    )
}

: > "$OUT/cold_perf_p2.txt"
run_cold_perf musl1336 /dev/shm/arch10x-out/musl /dev/shm/arch10x-out/musl -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    "-I$IN/corpus/libc/musl/arch/x86_64" "-I$IN/corpus/libc/musl/arch/generic" "-I$IN/corpus/musl-generated/obj/src/internal" \
    "-I$IN/corpus/libc/musl/src/include" "-I$IN/corpus/libc/musl/src/internal" "-I$IN/corpus/musl-generated/obj/include" \
    "-I$IN/corpus/libc/musl/include" -c "${MUSL_FILES[@]}"
run_cold_perf raddbg   "$RAD_DIR" /dev/shm/arch10x-out/raddbg.o "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/arch10x-out/raddbg.o
run_cold_perf radbin   "$RAD_DIR" /dev/shm/arch10x-out/radbin.o "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o /dev/shm/arch10x-out/radbin.o
run_cold_perf lnk      "$RAD_DIR" /dev/shm/arch10x-out/lnk.o    "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o /dev/shm/arch10x-out/lnk.o
run_cold_perf lua33_nocache    /dev/shm/arch10x-out/lua /dev/shm/arch10x-out/lua --no-preamble-pool --no-hdr-compose -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}"
run_cold_perf musl1336_nocache /dev/shm/arch10x-out/musl /dev/shm/arch10x-out/musl --no-preamble-pool --no-hdr-compose -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    "-I$IN/corpus/libc/musl/arch/x86_64" "-I$IN/corpus/libc/musl/arch/generic" "-I$IN/corpus/musl-generated/obj/src/internal" \
    "-I$IN/corpus/libc/musl/src/include" "-I$IN/corpus/libc/musl/src/internal" "-I$IN/corpus/musl-generated/obj/include" \
    "-I$IN/corpus/libc/musl/include" -c "${MUSL_FILES[@]}"

# Merge clean cold_perf.txt (first 4 corpora + remaining 6 rows!)
sed '/^=== CORPUS musl1336 ===$/,$d' "$OUT/cold_perf.txt" > "$OUT/cold_perf_merged.txt"
cat "$OUT/cold_perf_p2.txt" >> "$OUT/cold_perf_merged.txt"
mv "$OUT/cold_perf_merged.txt" "$OUT/cold_perf.txt"

# Exact warm per-stage Zen 5 breakdown via buster-wf --perf-stages 3 on all 5 single-TU corpora
{
    echo "=== STAGE sqlite3 ==="
    taskset -c 2 "$BIN/buster-wf" --perf-stages 3 "$IN/corpus/sqlite/sqlite3.c" /dev/shm/arch10x-out/s.o -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$IN/corpus/sqlite"
    echo "=== STAGE shell ==="
    taskset -c 2 "$BIN/buster-wf" --perf-stages 3 "$IN/corpus/sqlite/shell.c" /dev/shm/arch10x-out/s.o "-I$IN/corpus/sqlite"
    ( cd "$RAD_DIR"
      echo "=== STAGE raddbg ==="
      taskset -c 2 "$BIN/buster-wf" --perf-stages 3 ../src/raddbg/raddbg_main.c /dev/shm/arch10x-out/s.o "${RAD_FLAGS[@]}"
      echo "=== STAGE radbin ==="
      taskset -c 2 "$BIN/buster-wf" --perf-stages 3 ../src/radbin/radbin_main.c /dev/shm/arch10x-out/s.o "${RAD_FLAGS[@]}"
      echo "=== STAGE lnk ==="
      taskset -c 2 "$BIN/buster-wf" --perf-stages 3 ../src/linker/lnk.c /dev/shm/arch10x-out/s.o "${RAD_FLAGS[@]}"
    )
} > "$OUT/perf_stages.txt" 2>&1

{
    echo "=== AFTER RECEIPT A2 ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    cat /proc/loadavg
    ps -eo pid,user,pcpu,comm --sort=-pcpu | head -n 10
} > "$OUT/receipt_a2_after.txt"
rm -rf /dev/shm/arch10x-out
echo "HOLD_A2_PART1_DONE"
