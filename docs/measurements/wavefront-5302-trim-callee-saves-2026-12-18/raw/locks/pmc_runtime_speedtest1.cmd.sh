#!/usr/bin/env bash
set -euo pipefail
{ echo "=== BEFORE $(date -u +%FT%TZ) cpu10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?) gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ?) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } > /home/david/buster-fast-bench/5302-agy/final/locks/pmc_runtime_speedtest1.host.txt
rc=0
( bash -euo pipefail -c $'\n    RTB="$1"; OUT="$2"\n    ev="cycles:u,instructions:u,branches:u,branch-misses:u"\n    for arm in base head; do\n        taskset -c 2 perf stat -j -r 5 -e "$ev" -o "$OUT/ab/pmc_runtime/speedtest1_${arm}.json" \\\n            -- "$RTB/${arm}/speedtest1" --size 15 --memdb > /dev/null\n    done\n' _ /home/david/buster-fast-bench/5302-agy/final/work/bench_rt /home/david/buster-fast-bench/5302-agy/final/out ) || rc=$?
{ echo "=== AFTER $(date -u +%FT%TZ) rc=$rc ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } >> /home/david/buster-fast-bench/5302-agy/final/locks/pmc_runtime_speedtest1.host.txt
exit "$rc"
