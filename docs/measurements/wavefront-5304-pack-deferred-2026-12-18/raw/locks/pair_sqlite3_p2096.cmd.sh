#!/usr/bin/env bash
set -euo pipefail
{ echo "=== BEFORE $(date -Is) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12; } > /home/david/buster-fast-bench/5304-agy/locks/pair_sqlite3_p2096.host.txt
rc=0
( /home/david/buster-fast-bench/5304-agy/bin/wf_bench --cpu 2 --reps 19 --repeat 2 --raw /home/david/buster-fast-bench/5304-agy/out/ab/pair/sqlite3_p2096.raw --pair -- base /home/david/buster-fast-bench/5304-agy/bin/base/buster-wf-cc-p2096 -w -c -I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c -o /dev/shm/wf_5304_pair_sqlite3_p2096/base/sqlite3.o ::: head /home/david/buster-fast-bench/5304-agy/bin/head/buster-wf-cc-p2096 -w -c -I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c -o /dev/shm/wf_5304_pair_sqlite3_p2096/head/sqlite3.o ) || rc=$?
{ echo "=== AFTER $(date -Is) rc=$rc ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12; } >> /home/david/buster-fast-bench/5304-agy/locks/pair_sqlite3_p2096.host.txt
exit "$rc"
