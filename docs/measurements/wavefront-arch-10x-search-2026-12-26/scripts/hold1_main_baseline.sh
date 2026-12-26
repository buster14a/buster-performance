#!/usr/bin/env bash
# Hold 1 (<95s): Complete Current Main (d4857bb) 8-Corpus Cold & Stage Baseline + WFR1 Trace Generation
# Runs on Ryzen 7 9700X (benchpress), pinned to CPU 2 (taskset -c 2), under exclusive.sh!
set -euo pipefail

WORK="$HOME/buster-fast-bench/arch10x-agy"
BIN="$WORK/bin-main"
OUT="$WORK/results/hold1"
TRACES="$WORK/traces"
IN="$WORK/wavefront-inputs"
mkdir -p "$OUT" "$TRACES" /dev/shm/arch10x-out

# Record host & provenance receipt (before)
{
sync; sleep 1
    echo "=== BEFORE RECEIPT ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    uname -a
    cat /proc/loadavg
    cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || true
    cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || true
    ps -eo pid,user,pcpu,comm --sort=-pcpu | head -n 10
    sha256sum "$BIN/buster-wf-cc" "$BIN/buster-wf" "$BIN/wf_bench"
} > "$OUT/receipt_before.txt"

# Verify exact valid Zen 5 L1I / L2 perf event names on this kernel
perf list 2>/dev/null | grep -E "ic_tag_hit_miss|ic_cache_fill|l2_cache_accesses_from_dc_misses|ex_ret_brn" | head -n 20 > "$OUT/perf_events.txt" || true

# Check exact pinned corpus hashes via wf_bench --corpora check
BUSTER_CAMPAIGN_DIRECTORY="$WORK" "$BIN/wf_bench" --corpora check > "$OUT/corpora_check.txt" 2>&1

# Helper: run 1 corpus cold under perf stat -a -C 2 (Pass A: cycles:u,cycles:k,instructions:u,branches:u; Pass B: branch-misses:u + L1I/L2)
CLANG="$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang 2>/dev/null | head -n 1)"
if [ ! -x "$CLANG" ]; then CLANG="$(command -v clang)"; fi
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
CTEST_FILES=($(find "$IN/c-testsuite/tests/single-exec" -maxdepth 1 -name '*.c' | sort))
MUSL_FILES=($(find "$IN/corpus/libc/musl/src" -name '*.c' | sort))

# Pick valid L1I + L2 event names dynamically from perf_events.txt (NEVER use 0x81!)
EV_IC="ic_cache_fill_sys:u"
if grep -q "ic_tag_hit_miss.instruction_cache_miss" "$OUT/perf_events.txt"; then
    EV_IC="ic_tag_hit_miss.instruction_cache_miss:u"
fi
EV_L2="l2_cache_accesses_from_dc_misses:u"
if ! grep -q "l2_cache_accesses_from_dc_misses" "$OUT/perf_events.txt"; then
    EV_L2="L1-dcache-load-misses:u"
fi

run_cold_perf() {
    local label="$1" workdir="$2" out_o="$3"
    shift 3
    echo "=== CORPUS $label ===" >> "$OUT/cold_perf.txt"
    (
        cd "$workdir"
        # Warmup 1x into page cache + capture exact output byte size
        taskset -c 2 "$BIN/buster-wf-cc" "$@" >/dev/null 2>&1
        if [ -f "$out_o" ]; then
            echo "OUT_BYTES=$(stat -c%s "$out_o")" >> "$OUT/cold_perf.txt"
        elif [ -d "$out_o" ]; then
            echo "OUT_BYTES=$(find "$out_o" -name '*.o' -printf '%s\n' | awk '{s+=$1;n++} END{printf "%d FILES=%d",s,n}')" >> "$OUT/cold_perf.txt"
        fi
        # Pass A (5 reps, non-multiplexed 4 HW events)
        echo "--- PASS_A ---" >> "$OUT/cold_perf.txt"
        for r in 1 2 3 4 5; do
            perf stat -x, -a -C 2 -e cycles:u,cycles:k,instructions:u,branches:u -- taskset -c 2 "$BIN/buster-wf-cc" "$@" 2>> "$OUT/cold_perf.txt" >/dev/null
            echo "--- REP_END $r ---" >> "$OUT/cold_perf.txt"
        done
        # Pass B (3 reps, non-multiplexed 4 HW events)
        echo "--- PASS_B ---" >> "$OUT/cold_perf.txt"
        for r in 1 2 3; do
            perf stat -x, -a -C 2 -e "branch-misses:u,$EV_IC,ic_cache_fill_l2:u,$EV_L2" -- taskset -c 2 "$BIN/buster-wf-cc" "$@" 2>> "$OUT/cold_perf.txt" >/dev/null
            echo "--- REP_END $r ---" >> "$OUT/cold_perf.txt"
        done
    )
}

: > "$OUT/cold_perf.txt"
run_cold_perf sqlite3  /dev/shm/arch10x-out /dev/shm/arch10x-out/sqlite3.o  -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$IN/corpus/sqlite" "$IN/corpus/sqlite/sqlite3.c" -o /dev/shm/arch10x-out/sqlite3.o
run_cold_perf shell    /dev/shm/arch10x-out /dev/shm/arch10x-out/shell.o    -w -c "-I$IN/corpus/sqlite" "$IN/corpus/sqlite/shell.c" -o /dev/shm/arch10x-out/shell.o
mkdir -p /dev/shm/arch10x-out/lua /dev/shm/arch10x-out/ctest /dev/shm/arch10x-out/musl
run_cold_perf lua33    /dev/shm/arch10x-out/lua /dev/shm/arch10x-out/lua     -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}"
run_cold_perf ctest220 /dev/shm/arch10x-out/ctest /dev/shm/arch10x-out/ctest -w -c "${CTEST_FILES[@]}"
run_cold_perf musl1336 /dev/shm/arch10x-out/musl /dev/shm/arch10x-out/musl   -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    "-I$IN/corpus/libc/musl/arch/x86_64" "-I$IN/corpus/libc/musl/arch/generic" "-I$IN/corpus/musl-generated/obj/src/internal" \
    "-I$IN/corpus/libc/musl/src/include" "-I$IN/corpus/libc/musl/src/internal" "-I$IN/corpus/musl-generated/obj/include" \
    "-I$IN/corpus/libc/musl/include" -c "${MUSL_FILES[@]}"
run_cold_perf raddbg   "$RAD_DIR" /dev/shm/arch10x-out/raddbg.o "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/arch10x-out/raddbg.o
run_cold_perf radbin   "$RAD_DIR" /dev/shm/arch10x-out/radbin.o "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o /dev/shm/arch10x-out/radbin.o
run_cold_perf lnk      "$RAD_DIR" /dev/shm/arch10x-out/lnk.o    "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o /dev/shm/arch10x-out/lnk.o

# Also test strict zero-header-cache mode (--no-preamble-pool --no-hdr-compose) on multi-TU batches!
run_cold_perf lua33_nocache    /dev/shm/arch10x-out/lua /dev/shm/arch10x-out/lua     --no-preamble-pool --no-hdr-compose -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}"
run_cold_perf musl1336_nocache /dev/shm/arch10x-out/musl /dev/shm/arch10x-out/musl   --no-preamble-pool --no-hdr-compose -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    "-I$IN/corpus/libc/musl/arch/x86_64" "-I$IN/corpus/libc/musl/arch/generic" "-I$IN/corpus/musl-generated/obj/src/internal" \
    "-I$IN/corpus/libc/musl/src/include" "-I$IN/corpus/libc/musl/src/internal" "-I$IN/corpus/musl-generated/obj/include" \
    "-I$IN/corpus/libc/musl/include" -c "${MUSL_FILES[@]}"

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

# Record exact WFR1 traces for all 8 corpora (takes ~1s on 9700X; write temp .o files in /dev/shm!)
mkdir -p /dev/shm/arch10x-out/rec
( cd /dev/shm/arch10x-out/rec
  taskset -c 2 "$BIN/buster-wf" --record "$TRACES/sqlite3.wfr" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$IN/corpus/sqlite" "$IN/corpus/sqlite/sqlite3.c" -o /dev/shm/arch10x-out/t.o >/dev/null
  taskset -c 2 "$BIN/buster-wf" --record "$TRACES/shell.wfr"   -w -c "-I$IN/corpus/sqlite" "$IN/corpus/sqlite/shell.c" -o /dev/shm/arch10x-out/t.o >/dev/null
  taskset -c 2 "$BIN/buster-wf" --record "$TRACES/lua33.wfr"   -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}" >/dev/null
  taskset -c 2 "$BIN/buster-wf" --record "$TRACES/ctest220.wfr" -w -c "${CTEST_FILES[@]}" >/dev/null
  taskset -c 2 "$BIN/buster-wf" --record "$TRACES/musl1336.wfr" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
      "-I$IN/corpus/libc/musl/arch/x86_64" "-I$IN/corpus/libc/musl/arch/generic" "-I$IN/corpus/musl-generated/obj/src/internal" \
      "-I$IN/corpus/libc/musl/src/include" "-I$IN/corpus/libc/musl/src/internal" "-I$IN/corpus/musl-generated/obj/include" \
      "-I$IN/corpus/libc/musl/include" -c "${MUSL_FILES[@]}" >/dev/null
)
( cd "$RAD_DIR"
  taskset -c 2 "$BIN/buster-wf" --record "$TRACES/raddbg.wfr" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/arch10x-out/t.o >/dev/null
  taskset -c 2 "$BIN/buster-wf" --record "$TRACES/radbin.wfr" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o /dev/shm/arch10x-out/t.o >/dev/null
  taskset -c 2 "$BIN/buster-wf" --record "$TRACES/lnk.wfr"    "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o /dev/shm/arch10x-out/t.o >/dev/null
)
ls -la "$TRACES" > "$OUT/traces_ls.txt"

# Record after receipt & clean temp outputs
{
    echo "=== AFTER RECEIPT ==="
    date -u +"%Y-%m-%dT%H:%M:%SZ"
    cat /proc/loadavg
    ps -eo pid,user,pcpu,comm --sort=-pcpu | head -n 10
} > "$OUT/receipt_after.txt"
rm -rf /dev/shm/arch10x-out
echo "HOLD1_DONE"
