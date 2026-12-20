#!/usr/bin/env bash
set -euo pipefail
W="$HOME/buster-fast-bench/5523-antigravity"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
SHM="/dev/shm/5523-antigravity"
mkdir -p "$W/perf" "$W/logs" "$SHM"

{
    echo "=== BEFORE ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} > "$W/logs/run3_env.log"

# Build buster-wf (--perf-stages) on exact base/head for -O0 stage breakdown on 42f304a6c
if [ ! -x "$W/bin/head_buster_wf" ]; then
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$W/head/src" \
        "$W/head/tools/wavefront/wf_driver.c" -o "$W/bin/head_buster_wf" -lm
fi

SQL_C="$CORP/sqlite/sqlite3.c"
SQL_FLAGS=(-w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)

# Exact -O0 --perf-stages on 42f304a6c
taskset -c 2 "$W/bin/head_buster_wf" --perf-stages 5 "$SQL_C" "$SHM/sqlite3_stages.o" "${SQL_FLAGS[@]}" \
    > "$W/logs/sqlite3_o0_perf_stages.txt" 2>&1

# Warm page cache once
taskset -c 2 "$W/bin/wf_cc_p0" -c "${SQL_FLAGS[@]}" "$SQL_C" -o "$SHM/sqlite3_warm.o"

E1="cycles:u,instructions:u,branches:u,branch-misses:u"
E2="cycles:k,L1-icache-load-misses:u,cpu/event=0x64,umask=0x08/u,op_cache_hit_miss.op_cache_miss:u"
E3="L1-dcache-load-misses:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u,ex_ret_ops:u"

REPS=5
for pad in 0 512 1024; do
    # -O0 baseline
    for pass in 1 2 3; do
        case "$pass" in 1) ev="$E1" ;; 2) ev="$E2" ;; 3) ev="$E3" ;; esac
        taskset -c 2 perf stat -j -r "$REPS" -e "$ev" -o "$W/perf/sqlite3_o0_p${pad}_pass${pass}.json" -- \
            "$W/bin/wf_cc_p${pad}" -c "${SQL_FLAGS[@]}" "$SQL_C" -o "$SHM/sqlite3_o0.o"
    done
    # Arm 1 & Arm 2 x 3 modes
    for arm in arm1 arm2; do
        for mode in fe_only skip_fin full; do
            case "$mode" in
                fe_only)  mflags=(--fe-only) ;;
                skip_fin) mflags=(--skip-finalize --no-verify) ;;
                full)     mflags=(--no-verify) ;;
            esac
            for pass in 1 2 3; do
                case "$pass" in 1) ev="$E1" ;; 2) ev="$E2" ;; 3) ev="$E3" ;; esac
                taskset -c 2 perf stat -j -r "$REPS" -e "$ev" -o "$W/perf/sqlite3_${arm}_${mode}_p${pad}_pass${pass}.json" -- \
                    "$W/bin/${arm}_p${pad}" --file "$SQL_C" "${mflags[@]}" "${SQL_FLAGS[@]}" > /dev/null
            done
        done
    done
done

rm -rf "$SHM"
{
    echo "=== AFTER ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} >> "$W/logs/run3_env.log"
echo "RUN3_PERF_SQLITE_OK"
