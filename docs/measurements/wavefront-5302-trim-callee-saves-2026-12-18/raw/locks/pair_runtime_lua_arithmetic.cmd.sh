#!/usr/bin/env bash
set -euo pipefail
{ echo "=== BEFORE $(date -u +%FT%TZ) cpu10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?) gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ?) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } > /home/david/buster-fast-bench/5302-agy/final/locks/pair_runtime_lua_arithmetic.host.txt
rc=0
( /home/david/buster-fast-bench/5302-agy/final/bin/wf_bench --cpu 2 --reps 11 --repeat 2 --raw /home/david/buster-fast-bench/5302-agy/final/out/ab/pair_runtime/lua_arithmetic_400.raw --pair -- base /home/david/buster-fast-bench/5302-agy/final/work/bench_rt/base/lua54 /home/david/buster-fast-bench/5302-agy/final/work/bench_rt/lua_arithmetic_400.lua ::: head /home/david/buster-fast-bench/5302-agy/final/work/bench_rt/head/lua54 /home/david/buster-fast-bench/5302-agy/final/work/bench_rt/lua_arithmetic_400.lua ) || rc=$?
{ echo "=== AFTER $(date -u +%FT%TZ) rc=$rc ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } >> /home/david/buster-fast-bench/5302-agy/final/locks/pair_runtime_lua_arithmetic.host.txt
exit "$rc"
