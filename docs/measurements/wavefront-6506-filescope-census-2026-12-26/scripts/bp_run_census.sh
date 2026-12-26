#!/usr/bin/env bash
# Hold 2 on benchpress: run uninstrumented --perf-stages + perf stat + rdpmc FILE_SCOPE census on CPU 2.
set -euo pipefail

WORK="$HOME/buster-fast-bench/6506-agy"
BIN="$WORK/bin"
IN="$WORK/wavefront-inputs"
OUT="$WORK/out"
TMP="/dev/shm/6506-census-out"
rm -rf "$TMP"
mkdir -p "$OUT" "$TMP/lua" "$TMP/musl" "$TMP/musl_nc"

cleanup() { rm -rf "$TMP"; }
trap cleanup EXIT

{
    echo "=== BEFORE RECEIPT ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    uname -a
    cat /proc/loadavg
    cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || true
    cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || true
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
    cat "$OUT/bins.sha256"
} > "$OUT/receipt_before.txt"

CLANG="$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang 2>/dev/null | head -n 1)"
RAD_DIR="$IN/raddebugger/build"
mkdir -p "$RAD_DIR"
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
mapfile -t MUSL_FILES < <(python3 - "$IN/corpus/libc/musl/src" <<'PY'
import os, sys
root = sys.argv[1]
parts = sorted(d for d in os.listdir(root) if os.path.isdir(os.path.join(root, d)))
seen = set()
out = []
for sub in ("x86_64", ""):
    for p in parts:
        d = os.path.join(root, p, sub) if sub else os.path.join(root, p)
        if not os.path.isdir(d):
            continue
        for f in sorted(os.listdir(d)):
            if f.endswith(".c") and os.path.isfile(os.path.join(d, f)) and f not in seen:
                seen.add(f)
                out.append(os.path.join(d, f))
print("\n".join(out))
PY
)
echo "MUSL_COUNT=${#MUSL_FILES[@]}" >&2

# 1. Uninstrumented --perf-stages 3 on all 5 single-TU corpora
{
    echo "=== STAGE sqlite3 ==="
    taskset -c 2 "$BIN/buster-wf" --perf-stages 3 "$IN/corpus/sqlite/sqlite3.c" "$TMP/s.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$IN/corpus/sqlite"
    echo "=== STAGE shell ==="
    taskset -c 2 "$BIN/buster-wf" --perf-stages 3 "$IN/corpus/sqlite/shell.c" "$TMP/s.o" "-I$IN/corpus/sqlite"
    ( cd "$RAD_DIR"
      echo "=== STAGE raddbg ==="
      taskset -c 2 "$BIN/buster-wf" --perf-stages 3 ../src/raddbg/raddbg_main.c "$TMP/s.o" "${RAD_FLAGS[@]}"
      echo "=== STAGE radbin ==="
      taskset -c 2 "$BIN/buster-wf" --perf-stages 3 ../src/radbin/radbin_main.c "$TMP/s.o" "${RAD_FLAGS[@]}"
      echo "=== STAGE lnk ==="
      taskset -c 2 "$BIN/buster-wf" --perf-stages 3 ../src/linker/lnk.c "$TMP/s.o" "${RAD_FLAGS[@]}"
    )
} > "$OUT/perf_stages.txt" 2>&1

# 2. Uninstrumented perf stat (3 reps) + Instrumented rdpmc census (3 reps) on all 8 workloads
: > "$OUT/cold_perf.txt"
: > "$OUT/census_raw.txt"

run_one() {
    local label="$1" workdir="$2"
    shift 2
    echo "=== CORPUS $label ===" >> "$OUT/cold_perf.txt"
    echo "=== CORPUS $label ===" >> "$OUT/census_raw.txt"
    (
        cd "$workdir"
        # Warmup 1x
        taskset -c 2 "$BIN/buster-wf-cc" "$@" >/dev/null 2>&1
        for r in 1 2 3; do
            perf stat -x, -a -C 2 -e cycles:u,instructions:u,branches:u,branch-misses:u -- \
                taskset -c 2 "$BIN/buster-wf-cc" "$@" 2>> "$OUT/cold_perf.txt" >/dev/null
            echo "--- REP_END $r ---" >> "$OUT/cold_perf.txt"
        done
        for r in 1 2 3; do
            echo "--- CENSUS_REP $r ---" >> "$OUT/census_raw.txt"
            taskset -c 2 "$BIN/buster-wf-cc-census" "$@" 2>&1 >/dev/null | grep "^FS6506" >> "$OUT/census_raw.txt"
        done
    )
}

run_one raddbg "$RAD_DIR" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$TMP/raddbg.o"
run_one radbin "$RAD_DIR" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$TMP/radbin.o"
run_one lnk    "$RAD_DIR" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$TMP/lnk.o"
run_one sqlite3 "$TMP" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$IN/corpus/sqlite" "$IN/corpus/sqlite/sqlite3.c" -o "$TMP/sqlite3.o"
run_one shell   "$TMP" -w -c "-I$IN/corpus/sqlite" "$IN/corpus/sqlite/shell.c" -o "$TMP/shell.o"
run_one lua33   "$TMP/lua" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}"
run_one musl1336 "$TMP/musl" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    "-I$IN/corpus/libc/musl/arch/x86_64" "-I$IN/corpus/libc/musl/arch/generic" "-I$IN/corpus/musl-generated/obj/src/internal" \
    "-I$IN/corpus/libc/musl/src/include" "-I$IN/corpus/libc/musl/src/internal" "-I$IN/corpus/musl-generated/obj/include" \
    "-I$IN/corpus/libc/musl/include" -c "${MUSL_FILES[@]}"
run_one musl1336_nocache "$TMP/musl_nc" --no-preamble-pool --no-hdr-compose -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    "-I$IN/corpus/libc/musl/arch/x86_64" "-I$IN/corpus/libc/musl/arch/generic" "-I$IN/corpus/musl-generated/obj/src/internal" \
    "-I$IN/corpus/libc/musl/src/include" "-I$IN/corpus/libc/musl/src/internal" "-I$IN/corpus/musl-generated/obj/include" \
    "-I$IN/corpus/libc/musl/include" -c "${MUSL_FILES[@]}"

{
    echo "=== AFTER RECEIPT ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
} > "$OUT/receipt_after.txt"

echo "RUN_CENSUS_OK"
