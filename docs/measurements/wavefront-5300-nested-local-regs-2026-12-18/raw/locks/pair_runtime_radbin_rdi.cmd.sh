#!/usr/bin/env bash
set -euo pipefail
{ echo "=== BEFORE $(date -u +%FT%TZ) cpu10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?) gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ?) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } > /home/david/buster-fast-bench/5300-agy/locks/pair_runtime_radbin_rdi.host.txt
rc=0
( /home/david/buster-fast-bench/5300-agy/bin/wf_bench --cpu 2 --reps 11 --repeat 2 --raw /home/david/buster-fast-bench/5300-agy/out/ab/pair_runtime/radbin_rdi.raw --pair -- base /home/david/buster-fast-bench/5300-agy/work/bench_rt/base/radbin --rdi /home/david/buster-fast-bench/census-5253-5255-5292/work/fixtures/rad_server_c0 --out:/dev/shm/wf5300_rt_radbin/b.rdi --thread_count:1 ::: head /home/david/buster-fast-bench/5300-agy/work/bench_rt/head/radbin --rdi /home/david/buster-fast-bench/census-5253-5255-5292/work/fixtures/rad_server_c0 --out:/dev/shm/wf5300_rt_radbin/h.rdi --thread_count:1 ) || rc=$?
{ echo "=== AFTER $(date -u +%FT%TZ) rc=$rc ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } >> /home/david/buster-fast-bench/5300-agy/locks/pair_runtime_radbin_rdi.host.txt
exit "$rc"
