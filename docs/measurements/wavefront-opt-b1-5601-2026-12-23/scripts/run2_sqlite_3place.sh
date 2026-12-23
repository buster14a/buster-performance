#!/usr/bin/env bash
set -euo pipefail
W="$HOME/buster-fast-bench/5601-ag/bench"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
SHM="/dev/shm/5601-ag-r2"
mkdir -p "$W/perf" "$W/logs" "$W/bench_out" "$SHM"

{
    echo "=== BEFORE ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} > "$W/logs/run2_env.log"

SQL_C="$CORP/sqlite/sqlite3.c"
SQL_BYTES=$(stat -c%s "$SQL_C")
SQL_FLAGS=(-w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)

# Exact -O0 --perf-stages on same host
taskset -c 2 "$W/bin/head_buster_wf" --perf-stages 5 "$SQL_C" "$SHM/sqlite3_stages.o" "${SQL_FLAGS[@]}" \
    > "$W/logs/sqlite3_o0_perf_stages.txt" 2>&1

# Warm page cache once
taskset -c 2 "$W/bin/wf_cc_p0" -c "${SQL_FLAGS[@]}" "$SQL_C" -o "$SHM/sqlite3_warm.o"

# <= 4 events per perf stat pass!
E1="cycles:u,instructions:u,branches:u,branch-misses:u"
E2="cycles:k,L1-icache-load-misses:u,cpu/event=0x64,umask=0x08/u,op_cache_hit_miss.op_cache_miss:u"
E3="L1-dcache-load-misses:u,page-faults,minor-faults"

REPS=5
for pad in 0 512 1024; do
    # -O0 reference
    for pass in 1 2 3; do
        case "$pass" in 1) ev="$E1" ;; 2) ev="$E2" ;; 3) ev="$E3" ;; esac
        taskset -c 2 perf stat -j -r "$REPS" -e "$ev" -o "$W/perf/sqlite3_o0_p${pad}_pass${pass}.json" -- \
            "$W/bin/wf_cc_p${pad}" -c "${SQL_FLAGS[@]}" "$SQL_C" -o "$SHM/sqlite3_o0.o"
    done
    # Interleaved base vs head for each mode and pass!
    for mode in fe_only skip_fin full; do
        case "$mode" in
            fe_only)  mflags=(--fe-only) ;;
            skip_fin) mflags=(--skip-finalize --no-verify) ;;
            full)     mflags=(--no-verify) ;;
        esac
        for pass in 1 2 3; do
            case "$pass" in 1) ev="$E1" ;; 2) ev="$E2" ;; 3) ev="$E3" ;; esac
            for arm in base head; do
                taskset -c 2 perf stat -j -r "$REPS" -e "$ev" -o "$W/perf/sqlite3_${arm}_${mode}_p${pad}_pass${pass}.json" -- \
                    "$W/bin/${arm}_p${pad}" --file "$SQL_C" "${mflags[@]}" "${SQL_FLAGS[@]}" > /dev/null
            done
        done
    done
done

# Paired cold wall-time: base vs head full across all 3 placements (15 reps)
for pad in 0 512 1024; do
    "$W/bin/wf_bench" --cpu 2 --reps 15 --repeat 2 --bytes "$SQL_BYTES" --pair -- \
        base "$W/bin/base_p${pad}" --file "$SQL_C" --no-verify "${SQL_FLAGS[@]}" \
        ::: \
        head "$W/bin/head_p${pad}" --file "$SQL_C" --no-verify "${SQL_FLAGS[@]}" \
        > "$W/bench_out/pair_base_vs_head_p${pad}.txt"
done

rm -rf "$SHM"
{
    echo "=== AFTER ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} >> "$W/logs/run2_env.log"
echo "RUN2_SQLITE_3PLACE_OK"
