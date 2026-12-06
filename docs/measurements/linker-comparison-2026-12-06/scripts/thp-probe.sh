#!/bin/bash
# One hold: whether huge-page availability decides buster's time on the large debug links. For each input, rounds of
# buster on one lane, buster on one lane with transparent huge pages disabled (nothp), bald and mold on one thread
# (--no-fork, so that the counted process does the work), each run's output deleted at once. Per run: wall seconds
# and the system-wide /proc/vmstat deltas of page faults, THP faults allocated and fallen back, and compaction stalls.
D=$HOME/buster-fast-bench/linkers-claude
cd $D
mkdir -p results/thp
clang -O2 -Wall -o bin/nothp scripts/nothp.c
counters() { awk '/^(pgfault|thp_fault_alloc|thp_fault_fallback|compact_stall) /{printf "%s ", $2}' /proc/vmstat; }
for input in synthcpp_g synth_g; do
    out=results/thp/$input.tsv
    printf 'config\tround\twall_s\tpgfault\tthp_fault_alloc\tthp_fault_fallback\tcompact_stall\tmemfree_kb\n' > $out
    mkdir -p /dev/shm/linkers-claude/$input
    for round in 0 1 2 3 4 5; do
        while IFS= read -r line; do
            IFS=$'\t' read -r -a f <<< "$line"
            name=${f[0]}
            args=("${f[@]:3}")
            case $name in
                buster_1t) runs=("buster_1t" "nothp_buster_1t") ;;
                bald_1t|mold_1t) runs=("$name") ;;
                *) continue ;;
            esac
            for config in "${runs[@]}"; do
                case $config in
                    nothp_*) cmd=(bin/nothp "${args[@]}") ;;
                    bald_1t|mold_1t) cmd=("${args[0]}" --no-fork "${args[@]:1}") ;;
                    *) cmd=("${args[@]}") ;;
                esac
                sleep 0.3
                free=$(awk '/^MemFree:/{print $2}' /proc/meminfo)
                read -r a1 b1 c1 d1 <<< "$(counters)"
                start=$(date +%s.%N)
                taskset -c 2 "${cmd[@]}" > /dev/null 2>&1
                status=$?
                end=$(date +%s.%N)
                read -r a2 b2 c2 d2 <<< "$(counters)"
                rm -f /dev/shm/linkers-claude/$input/*
                [ $round = 0 ] && continue
                printf '%s\t%d\t%s\t%d\t%d\t%d\t%d\t%s\n' "$config" $round "$(awk "BEGIN{printf \"%.4f\", $end - $start}")" $((a2 - a1)) $((b2 - b1)) $((c2 - c1)) $((d2 - d1)) "$free" >> $out
                [ $status = 0 ] || echo "$config round $round exit $status" >> results/thp/errors.txt
            done
        done < scripts/lists/$input.1t.list
    done
    rm -rf /dev/shm/linkers-claude/$input
done
grep -E 'MemTotal|MemFree|^Cached|Shmem:' /proc/meminfo > results/thp/meminfo.txt
cat /sys/kernel/mm/transparent_hugepage/enabled /sys/kernel/mm/transparent_hugepage/defrag >> results/thp/meminfo.txt
