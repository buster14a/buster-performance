#!/usr/bin/env bash
set -euo pipefail
{ echo "=== BEFORE $(date -u +%FT%TZ) cpu10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?) gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ?) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } > /home/david/buster-fast-bench/5292-agy/final/locks/pair_link_bld_sqlite3_shell.host.txt
rc=0
( /home/david/buster-fast-bench/5292-agy/final/bin/wf_bench --cpu 2 --reps 25 --repeat 2 --raw /home/david/buster-fast-bench/5292-agy/final/out/ab/pair_link/bld_sqlite3_shell.raw --pair -- base /home/david/buster-fast-bench/5292-agy/final/bin/buster-ld @/home/david/buster-fast-bench/5292-agy/final/work/rsp/sqlite3_shell_base_shm.rsp ::: head /home/david/buster-fast-bench/5292-agy/final/bin/buster-ld @/home/david/buster-fast-bench/5292-agy/final/work/rsp/sqlite3_shell_head_shm.rsp ) || rc=$?
{ echo "=== AFTER $(date -u +%FT%TZ) rc=$rc ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } >> /home/david/buster-fast-bench/5292-agy/final/locks/pair_link_bld_sqlite3_shell.host.txt
exit "$rc"
