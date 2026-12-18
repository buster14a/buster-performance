#!/usr/bin/env bash
set -euo pipefail
{ echo "=== BEFORE $(date -u +%FT%TZ) cpu10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?) gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ?) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } > /home/david/buster-fast-bench/5302-agy/final/locks/check_call_graph.host.txt
rc=0
( bash -euo pipefail -c $'\n    HEAD="$1"; OUT="$2"\n    cd "$HEAD"\n    ./build.sh --config Release > "$OUT/build_sh_release.log" 2>&1\n    ./build.sh check-call-graph --config Release > "$OUT/check_call_graph.log" 2>&1\n    tail -n 5 "$OUT/check_call_graph.log"\n' _ /home/david/buster-fast-bench/5302-agy/final/head /home/david/buster-fast-bench/5302-agy/final/out ) || rc=$?
{ echo "=== AFTER $(date -u +%FT%TZ) rc=$rc ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } >> /home/david/buster-fast-bench/5302-agy/final/locks/check_call_graph.host.txt
exit "$rc"
