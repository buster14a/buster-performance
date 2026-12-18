#!/usr/bin/env bash
set -euo pipefail
{ echo "=== BEFORE $(date -u +%FT%TZ) cpu10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?) gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ?) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } > /home/david/buster-fast-bench/5292-agy/final/locks/pmc_bld_sqlite3_shell.host.txt
rc=0
( bash -euo pipefail -c $'\n        BLD="$1"; WORK="$2"; OUT="$3"; W="$4"\n        ev="cycles:u,cycles:k,instructions:u,branches:u"\n        for arm in base head; do\n            taskset -c 2 perf stat -j -r 9 -e "$ev" -o "$OUT/ab/pmc/bld_${W}_${arm}.json" \\\n                -- "$BLD" @"$WORK/rsp/${W}_${arm}_shm.rsp"\n            : > "$OUT/ab/bld_time/${W}_${arm}.txt"\n            for i in $(seq 1 11); do\n                taskset -c 2 "$BLD" --time @"$WORK/rsp/${W}_${arm}_shm.rsp" 2>> "$OUT/ab/bld_time/${W}_${arm}.txt"\n            done\n        done\n    ' _ /home/david/buster-fast-bench/5292-agy/final/bin/buster-ld /home/david/buster-fast-bench/5292-agy/final/work /home/david/buster-fast-bench/5292-agy/final/out sqlite3_shell ) || rc=$?
{ echo "=== AFTER $(date -u +%FT%TZ) rc=$rc ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } >> /home/david/buster-fast-bench/5292-agy/final/locks/pmc_bld_sqlite3_shell.host.txt
exit "$rc"
