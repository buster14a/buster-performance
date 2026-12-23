#!/usr/bin/env bash
set -euo pipefail
W="$HOME/buster-fast-bench/5601-ag/bench"
INP="$HOME/buster-fast-bench/5601-ag/inputs"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
SHM="/dev/shm/5601-ag-r3"
mkdir -p "$W/perf" "$W/logs" "$W/dumps" "$SHM"

{
    echo "=== BEFORE ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} > "$W/logs/run3_env.log"

# 1. wf_opt_ir_test (Homes IR + 4x N linear complexity guard)
taskset -c 2 "$W/bin/wf_opt_test" > "$W/logs/wf_opt_test.log" 2>&1

# 2. Multi-corpus PMU (interleaved base vs head, E1 + E2, r=3) on lua33, raddbg_main.c, musl (1,336 units)
E1="cycles:u,instructions:u,branches:u,branch-misses:u"
E2="cycles:k,L1-icache-load-misses:u,cpu/event=0x64,umask=0x08/u,op_cache_hit_miss.op_cache_miss:u"
SQL_C="$CORP/sqlite/sqlite3.c"
SQL_FLAGS=(-w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
LUA_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
RAD_FLAGS=(--unity-lazy -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES \
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 \
    '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
    "-I$INP/raddebugger/src" "-I$INP/raddebugger/build" -I/usr/include/freetype2)
MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    "-I$CORP/libc/musl/arch/x86_64" "-I$CORP/libc/musl/arch/generic" \
    "-I$CORP/musl-generated/obj/src/internal" "-I$CORP/libc/musl/src/include" \
    "-I$CORP/libc/musl/src/internal" "-I$CORP/musl-generated/obj/include" \
    "-I$CORP/libc/musl/include")

for mode in fe_only skip_fin full; do
    case "$mode" in
        fe_only)  mflags=(--fe-only) ;;
        skip_fin) mflags=(--skip-finalize --no-verify) ;;
        full)     mflags=(--no-verify) ;;
    esac
    for pass in 1 2; do
        case "$pass" in 1) ev="$E1" ;; 2) ev="$E2" ;; esac
        for arm in base head; do
            taskset -c 2 perf stat -j -r 3 -e "$ev" -o "$W/perf/lua33_${arm}_${mode}_pass${pass}.json" -- \
                "$W/bin/${arm}_p0" --batch "$W/meta/lua33.list" "${mflags[@]}" "${LUA_FLAGS[@]}" \
                > "$W/logs/lua33_${arm}_${mode}.log"
            taskset -c 2 perf stat -j -r 3 -e "$ev" -o "$W/perf/raddbg_${arm}_${mode}_pass${pass}.json" -- \
                "$W/bin/${arm}_p0" --file "$INP/raddebugger/src/raddbg/raddbg_main.c" "${mflags[@]}" "${RAD_FLAGS[@]}" \
                > "$W/logs/raddbg_${arm}_${mode}.log"
            taskset -c 2 perf stat -j -r 3 -e "$ev" -o "$W/perf/musl_${arm}_${mode}_pass${pass}.json" -- \
                "$W/bin/${arm}_p0" --batch "$W/meta/musl1336.list" "${mflags[@]}" "${MUSL_FLAGS[@]}" \
                > "$W/logs/musl_${arm}_${mode}.log" 2>&1 || true
        done
    done
done

# 2b. Verify all 1,336 musl units on head (1,335 via batch + iconv.c singly, since batch uses default 64 KiB data_cap)
{
    taskset -c 2 "$W/bin/head_p0" --batch "$W/meta/musl1336.list" "${MUSL_FLAGS[@]}" || true
    taskset -c 2 "$W/bin/head_p0" --file "$CORP/libc/musl/src/locale/iconv.c" "${MUSL_FLAGS[@]}"
} > "$W/logs/musl_head_verify.log" 2>&1

# 3. Dump verified WFIRBIN1 for base and head on sqlite3, lvm, raddbg and measure real B2 K-RA quality (w_spills + w_edge)
{
    for arm in base head; do
        echo "=== B1 VERIFY + DUMP ($arm) ==="
        taskset -c 2 "$W/bin/${arm}_p0" --file "$SQL_C" --require-fn sqlite3VdbeExec --require-fn yy_reduce \
            --dump-bin "$SHM/${arm}_sqlite3.wfir" "${SQL_FLAGS[@]}"
        taskset -c 2 "$W/bin/${arm}_p0" --file "$INP/lua/src/lvm.c" --require-fn luaV_execute \
            --dump-bin "$SHM/${arm}_lvm.wfir" "${LUA_FLAGS[@]}"
        taskset -c 2 "$W/bin/${arm}_p0" --file "$INP/raddebugger/src/raddbg/raddbg_main.c" \
            --dump-bin "$SHM/${arm}_raddbg.wfir" "${RAD_FLAGS[@]}"
    done
    echo "=== WFIRBIN1 SHA256 ==="
    sha256sum "$SHM/"*.wfir
    echo "=== REAL B2 K-RA QUALITY (--verify --iters 10) ==="
    for corp in sqlite3 lvm raddbg; do
        for arm in base head; do
            echo "--- B2 $corp $arm ---"
            taskset -c 2 "$W/bin/${arm}_b2" --dump "$SHM/${arm}_${corp}.wfir" --verify --iters 10
        done
    done
} | tee "$W/logs/b2_quality.log"

# 4. Top-symbol Zen 5 profile on head_p0 sqlite3.c (cycles:u lower & full, branch-misses:u full)
taskset -c 2 perf record -F 19999 -e cycles:u -o "$SHM/head_lo.data" -- \
    bash -c 'for i in $(seq 1 20); do "$1" --file "$2" --skip-finalize --no-verify -w "-I$3" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION > /dev/null; done' \
    _ "$W/bin/head_p0" "$SQL_C" "$CORP/sqlite" 2>/dev/null
perf report -i "$SHM/head_lo.data" --stdio --no-children --percent-limit 0.5 > "$W/logs/perf_top_head_lower.txt"

taskset -c 2 perf record -F 19999 -e cycles:u -o "$SHM/head_full.data" -- \
    bash -c 'for i in $(seq 1 20); do "$1" --file "$2" --no-verify -w "-I$3" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION > /dev/null; done' \
    _ "$W/bin/head_p0" "$SQL_C" "$CORP/sqlite" 2>/dev/null
perf report -i "$SHM/head_full.data" --stdio --no-children --percent-limit 0.5 > "$W/logs/perf_top_head_full.txt"

taskset -c 2 perf record -F 19999 -e branch-misses:u -o "$SHM/head_bmiss.data" -- \
    bash -c 'for i in $(seq 1 20); do "$1" --file "$2" --no-verify -w "-I$3" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION > /dev/null; done' \
    _ "$W/bin/head_p0" "$SQL_C" "$CORP/sqlite" 2>/dev/null
perf report -i "$SHM/head_bmiss.data" --stdio --no-children --percent-limit 0.5 > "$W/logs/perf_top_head_bmiss.txt"

rm -rf "$SHM"
{
    echo "=== AFTER ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} >> "$W/logs/run3_env.log"
echo "RUN3_MULTICORPUS_B2_OK"
