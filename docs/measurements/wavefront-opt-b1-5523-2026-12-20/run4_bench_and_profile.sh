#!/usr/bin/env bash
set -euo pipefail
W="$HOME/buster-fast-bench/5523-antigravity"
INP="$HOME/buster-fast-bench/5270-agy/inputs"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
SHM="/dev/shm/5523-antigravity-r4"
mkdir -p "$W/bench" "$W/perf" "$W/logs" "$SHM"

{
    echo "=== BEFORE ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} > "$W/logs/run4_env.log"

SQL_C="$CORP/sqlite/sqlite3.c"
SQL_BYTES=$(stat -c%s "$SQL_C")
SQL_FLAGS=(-w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)

# 1. Paired cold wall-time: Arm 1 vs Arm 2 (3 placements, 15 reps)
for pad in 0 512 1024; do
    "$W/bin/wf_bench" --cpu 2 --reps 15 --repeat 2 --bytes "$SQL_BYTES" --pair -- \
        arm1 "$W/bin/arm1_p${pad}" --file "$SQL_C" --no-verify "${SQL_FLAGS[@]}" \
        ::: \
        arm2 "$W/bin/arm2_p${pad}" --file "$SQL_C" --no-verify "${SQL_FLAGS[@]}" \
        > "$W/bench/pair_arm1_vs_arm2_p${pad}.txt"
done

# 2. Paired cold wall-time: -O0 vs Arm 2 full (3 placements, 15 reps)
for pad in 0 512 1024; do
    "$W/bin/wf_bench" --cpu 2 --reps 15 --repeat 2 --bytes "$SQL_BYTES" --pair -- \
        o0 "$W/bin/wf_cc_p${pad}" -c "${SQL_FLAGS[@]}" "$SQL_C" -o "$SHM/o0.o" \
        ::: \
        arm2 "$W/bin/arm2_p${pad}" --file "$SQL_C" --no-verify "${SQL_FLAGS[@]}" \
        > "$W/bench/pair_o0_vs_arm2_p${pad}.txt"
done

# 3. Multi-corpus PMU (E1+E2, p0, r=3) for lua33, raddbg, musl1336
E1="cycles:u,instructions:u,branches:u,branch-misses:u"
E2="cycles:k,L1-icache-load-misses:u,cpu/event=0x64,umask=0x08/u,op_cache_hit_miss.op_cache_miss:u"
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

for arm in arm1 arm2; do
    for mode in fe_only skip_fin full; do
        case "$mode" in
            fe_only)  mflags=(--fe-only) ;;
            skip_fin) mflags=(--skip-finalize --no-verify) ;;
            full)     mflags=(--no-verify) ;;
        esac
        for pass in 1 2; do
            case "$pass" in 1) ev="$E1" ;; 2) ev="$E2" ;; esac
            taskset -c 2 perf stat -j -r 3 -e "$ev" -o "$W/perf/lua33_${arm}_${mode}_pass${pass}.json" -- \
                "$W/bin/${arm}_p0" --batch "$INP/lua33.list" "${mflags[@]}" "${LUA_FLAGS[@]}" > /dev/null
            taskset -c 2 perf stat -j -r 3 -e "$ev" -o "$W/perf/raddbg_${arm}_${mode}_pass${pass}.json" -- \
                "$W/bin/${arm}_p0" --file "$INP/raddebugger/src/raddbg/raddbg_main.c" "${mflags[@]}" "${RAD_FLAGS[@]}" > /dev/null
        done
    done
done

# 4. Zen 5 top-symbol cycles:u profile (perf record -F 19999) for Arm 2 Lower and Full on sqlite3.c (20 iters loop)
taskset -c 2 perf record -F 19999 -e cycles:u -o "$SHM/arm2_lo.data" -- \
    bash -c 'for i in $(seq 1 25); do "$1" --file "$2" --skip-finalize --no-verify -w "-I$3" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION > /dev/null; done' \
    _ "$W/bin/arm2_p0" "$SQL_C" "$CORP/sqlite" 2>/dev/null
perf report -i "$SHM/arm2_lo.data" --stdio --no-children --percent-limit 0.5 > "$W/logs/perf_top_arm2_lower.txt"

taskset -c 2 perf record -F 19999 -e cycles:u -o "$SHM/arm2_full.data" -- \
    bash -c 'for i in $(seq 1 25); do "$1" --file "$2" --no-verify -w "-I$3" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION > /dev/null; done' \
    _ "$W/bin/arm2_p0" "$SQL_C" "$CORP/sqlite" 2>/dev/null
perf report -i "$SHM/arm2_full.data" --stdio --no-children --percent-limit 0.5 > "$W/logs/perf_top_arm2_full.txt"

taskset -c 2 perf record -F 19999 -e branch-misses:u -o "$SHM/arm2_bmiss.data" -- \
    bash -c 'for i in $(seq 1 25); do "$1" --file "$2" --no-verify -w "-I$3" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION > /dev/null; done' \
    _ "$W/bin/arm2_p0" "$SQL_C" "$CORP/sqlite" 2>/dev/null
perf report -i "$SHM/arm2_bmiss.data" --stdio --no-children --percent-limit 0.5 > "$W/logs/perf_top_arm2_bmiss.txt"

rm -rf "$SHM"
{
    echo "=== AFTER ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} >> "$W/logs/run4_env.log"
echo "RUN4_BENCH_PROF_OK"
