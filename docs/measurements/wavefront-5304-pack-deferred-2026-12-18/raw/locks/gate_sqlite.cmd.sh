#!/usr/bin/env bash
set -euo pipefail
{ echo "=== BEFORE $(date -Is) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12; } > /home/david/buster-fast-bench/5304-agy/locks/gate_sqlite.host.txt
rc=0
( /home/david/buster-fast-bench/5304-agy/bin/wf_gates --repo /home/david/buster-fast-bench/5304-agy/head --clang /home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang --corpus /var/lib/buster-9700x/corpora/preprocessor-391e729af658 --ctest /home/david/buster-fast-bench/5304-agy/ctest/tests/single-exec --lua /home/david/buster-fast-bench/census-5241-5244-5223-backend/corpora/lua-5.4.8/src --lua-scripts /home/david/buster-fast-bench/census-5321-5287/corpora/lua_scripts --rad /home/david/buster-fast-bench/census-5241-5244-5223-backend/corpora/rad --tmp /dev/shm/wf_5304_gates_3505392 --keep-tmp --only sqlite ) || rc=$?
{ echo "=== AFTER $(date -Is) rc=$rc ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12; } >> /home/david/buster-fast-bench/5304-agy/locks/gate_sqlite.host.txt
exit "$rc"
