#!/usr/bin/env bash
set -euo pipefail
{ echo "=== BEFORE $(date -u +%FT%TZ) cpu10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?) gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ?) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } > /home/david/buster-fast-bench/5300-agy/locks/arm_cmp_lua_suite.host.txt
rc=0
( /home/david/buster-fast-bench/5300-agy/bin/wf_bench --cpu 2 --reps 9 --repeat 2 --raw /home/david/buster-fast-bench/5300-agy/out/arm_cmp/lua_suite_arm1_vs_head.raw --pair -- arm1 /home/david/buster-fast-bench/5300-agy/work/bench_rt/arm1/lua54 /home/david/buster-fast-bench/5300-agy/work/bench_rt/lua_suite_400.lua ::: head /home/david/buster-fast-bench/5300-agy/work/bench_rt/head/lua54 /home/david/buster-fast-bench/5300-agy/work/bench_rt/lua_suite_400.lua ) || rc=$?
{ echo "=== AFTER $(date -u +%FT%TZ) rc=$rc ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } >> /home/david/buster-fast-bench/5300-agy/locks/arm_cmp_lua_suite.host.txt
exit "$rc"
