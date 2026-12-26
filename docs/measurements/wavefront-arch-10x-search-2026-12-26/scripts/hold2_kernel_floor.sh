#!/usr/bin/env bash
# Hold 2 (<65s): Direct Physical & Linux Kernel Cold-Process Floor Probe on Ryzen 7 9700X (CPU 2)
# Measures: (1) static minimal exit binary, (2) read all exact corpus inputs + AVX-512 full scan +
# 2 MiB THP scratch + matched single/multi-TU .o output write for ALL 8 corpora!
set -euo pipefail

WORK="$HOME/buster-fast-bench/arch10x-agy"
PROTOS="$WORK/protos"
OUT="$WORK/results/hold2"
IN="$WORK/wavefront-inputs"
CLANG="$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang 2>/dev/null | head -n 1)"
if [ ! -x "$CLANG" ]; then CLANG="$(command -v clang)"; fi
mkdir -p "$OUT" /dev/shm/arch10x-kf

{
sync; sleep 1
    echo "=== BEFORE RECEIPT ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    cat /proc/loadavg
    ps -eo pid,user,pcpu,comm --sort=-pcpu | head -n 10
} > "$OUT/receipt_before.txt"

# Build proto_kernel_floor (normal dynamic + minimal static exit control)
ZN5="-O3 -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5"
"$CLANG" $ZN5 "$PROTOS/proto_kernel_floor.c" -o "$OUT/proto_kf"
cat > "$OUT/min_exit.c" << 'EOF'
int main(void) { return 0; }
EOF
"$CLANG" -O2 "$OUT/min_exit.c" -o "$OUT/min_exit_dyn"
"$CLANG" -O2 -static "$OUT/min_exit.c" -o "$OUT/min_exit_static" 2>/dev/null || cp "$OUT/min_exit_dyn" "$OUT/min_exit_static"
sha256sum "$OUT/proto_kf" "$OUT/min_exit_dyn" "$OUT/min_exit_static" > "$OUT/sha256.txt"

# Gather exact input file lists for all 8 corpora (note: single-TU RAD corpora read ~200+ included files; we measure exact main file + headers via strace/find!)
# For RAD, measure exact raddebugger/src tree read (or all .h/.c under src/raddbg, src/radbin, src/linker + base/os/etc. — actually let's measure exact bytes read by buster-wf-cc using strace -e openat once!)
BIN="$WORK/bin-main"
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

# Grab exact output sizes from Hold 1 (fallback defaults if needed)
get_ob() {
    local c="$1" def="$2"
    local v=""
    if [ -f "$WORK/results/hold1/cold_perf.txt" ]; then
        v=$(awk -v tgt="=== CORPUS $c ===" '$0==tgt{f=1;next} /^=== CORPUS /{f=0} f && /^OUT_BYTES=/{sub("OUT_BYTES=",""); print $1; exit}' "$WORK/results/hold1/cold_perf.txt")
    fi
    echo "${v:-$def}"
}

SQL_OB=$(get_ob sqlite3 1600000)
SHL_OB=$(get_ob shell 260000)
RDB_OB=$(get_ob raddbg 6800000)
RBN_OB=$(get_ob radbin 2200000)
LNK_OB=$(get_ob lnk 2800000)

LUA_FILES=($(find "$IN/lua/src" -maxdepth 1 -name '*.c' ! -name 'luac.c' | sort))
CTEST_FILES=($(find "$IN/c-testsuite/tests/single-exec" -maxdepth 1 -name '*.c' | sort))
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
RAD_ALL_SRCS=($(find "$IN/raddebugger/src" -name '*.c' -o -name '*.h' | sort))

# Build filelists for proto_kernel_floor
printf "%s\n" "$IN/corpus/sqlite/sqlite3.c" > "$OUT/fl_sqlite3.txt"
printf "%s\n" "$IN/corpus/sqlite/shell.c" "$IN/corpus/sqlite/sqlite3.h" > "$OUT/fl_shell.txt"
printf "%s\n" "${LUA_FILES[@]}" > "$OUT/fl_lua33.txt"
printf "%s\n" "${CTEST_FILES[@]}" > "$OUT/fl_ctest220.txt"
printf "%s\n" "${MUSL_FILES[@]}" > "$OUT/fl_musl1336.txt"
# Exact file lists opened by buster-wf-cc for raddbg/radbin/lnk if strace available, else representative src subset
if command -v strace >/dev/null 2>&1; then
    ( set +o pipefail
      cd "$RAD_DIR"
      strace -f -e trace=openat "$BIN/buster-wf-cc" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/arch10x-kf/t.o 2>&1 | sed -n 's/.*openat([^,]*, "\([^"]*\)", O_RDONLY.*) = [0-9].*/\1/p' | while read -r p; do [ -f "$p" ] && readlink -f "$p"; done | sort -u > "$OUT/fl_raddbg.txt"
      strace -f -e trace=openat "$BIN/buster-wf-cc" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o /dev/shm/arch10x-kf/t.o 2>&1 | sed -n 's/.*openat([^,]*, "\([^"]*\)", O_RDONLY.*) = [0-9].*/\1/p' | while read -r p; do [ -f "$p" ] && readlink -f "$p"; done | sort -u > "$OUT/fl_radbin.txt"
      strace -f -e trace=openat "$BIN/buster-wf-cc" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o /dev/shm/arch10x-kf/t.o 2>&1 | sed -n 's/.*openat([^,]*, "\([^"]*\)", O_RDONLY.*) = [0-9].*/\1/p' | while read -r p; do [ -f "$p" ] && readlink -f "$p"; done | sort -u > "$OUT/fl_lnk.txt"
    ) || true
fi
for f in fl_raddbg.txt fl_radbin.txt fl_lnk.txt; do
    if [ ! -s "$OUT/$f" ]; then printf "%s\n" "${RAD_ALL_SRCS[@]}" > "$OUT/$f"; fi
done

measure_kf() {
    local label="$1"
    shift
    echo "=== KF $label ===" >> "$OUT/kf_perf.txt"
    taskset -c 2 "$@" >/dev/null 2>&1 || true
    for r in 1 2 3 4 5; do
        perf stat -x, -a -C 2 -e cycles:u,cycles:k,page-faults,instructions:u -- taskset -c 2 "$@" 2>> "$OUT/kf_perf.txt" >/dev/null
        echo "--- REP_END $r ---" >> "$OUT/kf_perf.txt"
    done
}

: > "$OUT/kf_perf.txt"
measure_kf exit_dyn    "$OUT/min_exit_dyn"
measure_kf exit_static "$OUT/min_exit_static"
measure_kf sqlite3     "$OUT/proto_kf" read_write /dev/shm/arch10x-kf/sqlite3.o "$SQL_OB" "$OUT/fl_sqlite3.txt"
measure_kf shell       "$OUT/proto_kf" read_write /dev/shm/arch10x-kf/shell.o   "$SHL_OB" "$OUT/fl_shell.txt"
measure_kf raddbg      "$OUT/proto_kf" read_write /dev/shm/arch10x-kf/raddbg.o  "$RDB_OB" "$OUT/fl_raddbg.txt"
measure_kf radbin      "$OUT/proto_kf" read_write /dev/shm/arch10x-kf/radbin.o  "$RBN_OB" "$OUT/fl_radbin.txt"
measure_kf lnk         "$OUT/proto_kf" read_write /dev/shm/arch10x-kf/lnk.o     "$LNK_OB" "$OUT/fl_lnk.txt"
mkdir -p "$RAD_DIR" /dev/shm/arch10x-kf/lua /dev/shm/arch10x-kf/ctest /dev/shm/arch10x-kf/musl
measure_kf lua33       "$OUT/proto_kf" multi_tu /dev/shm/arch10x-kf/lua   17980 "$OUT/fl_lua33.txt"
measure_kf ctest220    "$OUT/proto_kf" multi_tu /dev/shm/arch10x-kf/ctest  2092 "$OUT/fl_ctest220.txt"
measure_kf musl1336    "$OUT/proto_kf" multi_tu /dev/shm/arch10x-kf/musl   2526 "$OUT/fl_musl1336.txt"

wc -l "$OUT"/fl_*.txt > "$OUT/file_counts.txt"
{
    echo "=== AFTER RECEIPT ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    cat /proc/loadavg
    ps -eo pid,user,pcpu,comm --sort=-pcpu | head -n 10
} > "$OUT/receipt_after.txt"
rm -rf /dev/shm/arch10x-kf
echo "HOLD2_DONE"
