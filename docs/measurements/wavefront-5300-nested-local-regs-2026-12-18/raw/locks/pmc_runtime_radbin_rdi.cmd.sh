#!/usr/bin/env bash
set -euo pipefail
{ echo "=== BEFORE $(date -u +%FT%TZ) cpu10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?) gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ?) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } > /home/david/buster-fast-bench/5300-agy/locks/pmc_runtime_radbin_rdi.host.txt
rc=0
( bash -euo pipefail -c $'\n    RTB="$1"; OUT="$2"; FIX="$3"; TMP="$4"\n    ev="cycles:u,instructions:u,branches:u,branch-misses:u"\n    for arm in base head; do\n        taskset -c 2 perf stat -j -r 5 -e "$ev" -o "$OUT/ab/pmc_runtime/radbin_rdi_${arm}.json" \\\n            -- "$RTB/${arm}/radbin" --rdi "$FIX/rad_server_c0" --out:"$TMP/${arm}.rdi" --thread_count:1 > /dev/null 2>&1\n    done\n' _ /home/david/buster-fast-bench/5300-agy/work/bench_rt /home/david/buster-fast-bench/5300-agy/out /home/david/buster-fast-bench/census-5253-5255-5292/work/fixtures /dev/shm/wf5300_rt_radbin ) || rc=$?
{ echo "=== AFTER $(date -u +%FT%TZ) rc=$rc ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } >> /home/david/buster-fast-bench/5300-agy/locks/pmc_runtime_radbin_rdi.host.txt
exit "$rc"
