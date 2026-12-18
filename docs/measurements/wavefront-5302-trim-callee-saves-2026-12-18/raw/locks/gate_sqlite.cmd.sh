#!/usr/bin/env bash
set -euo pipefail
{ echo "=== BEFORE $(date -u +%FT%TZ) cpu10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?) gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ?) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } > /home/david/buster-fast-bench/5302-agy/final/locks/gate_sqlite.host.txt
rc=0
( /home/david/buster-fast-bench/5302-agy/final/bin/wf_gates --repo /home/david/buster-fast-bench/5302-agy/final/head --clang /home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang --corpus /var/lib/buster-9700x/corpora/preprocessor-391e729af658 --lua /home/david/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src --lua-scripts /home/david/buster-fast-bench/census-5321-5287/corpora/lua_scripts --ctest /home/david/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec --rad /home/david/buster-fast-bench/census-5254-5282-5289/corpora/rad --tmp /dev/shm/wf_5302_final_gates --keep-tmp --only sqlite ) || rc=$?
{ echo "=== AFTER $(date -u +%FT%TZ) rc=$rc ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } >> /home/david/buster-fast-bench/5302-agy/final/locks/gate_sqlite.host.txt
exit "$rc"
