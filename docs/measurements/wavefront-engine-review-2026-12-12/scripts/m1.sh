#!/usr/bin/env bash
set -uo pipefail
BASE="$HOME/buster-fast-bench/wf-review-claude"
WF="$BASE/bin/buster-wf"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
SQL="$CORPUS/sqlite/sqlite3.c"
SHM=$(mktemp -d /dev/shm/claude-wfrev.XXXXXX)
trap 'rm -rf "$SHM"' EXIT
echo "== context"; date -u +%FT%TZ; uname -r; cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor /sys/devices/system/cpu/cpufreq/boost 2>/dev/null
cat /sys/kernel/mm/transparent_hugepage/enabled
ls -la "$SQL"; sha256sum "$SQL" | cut -c1-16
echo "== warm sqlite default"
taskset -c 2 "$WF" --bench-warm 15 "$SQL" "$SHM/w.o" -I"$CORPUS/sqlite"
taskset -c 2 "$WF" --bench-warm 15 "$SQL" "$SHM/w.o" -I"$CORPUS/sqlite"
echo "== front only"
taskset -c 2 "$WF" --bench-front 15 "$SQL" -I"$CORPUS/sqlite"
echo "== cold x9 wall (ms)"
for i in 1 2 3 4 5 6 7 8 9; do
  s=$(date +%s%N); taskset -c 2 "$WF" -c -w -I"$CORPUS/sqlite" "$SQL" -o "$SHM/c.o"; e=$(date +%s%N); echo -n "$(( (e-s)/1000 )) "
done; echo
ls -la "$SHM/c.o"; sha256sum "$SHM/c.o" | cut -c1-16
size -A "$SHM/c.o" | head -30
echo "== perf stat cold (r=7)"
taskset -c 2 perf stat -r 7 -e task-clock,cycles:u,cycles:k,instructions:u,instructions:k,branches:u,branch-misses:u,page-faults -- "$WF" -c -w -I"$CORPUS/sqlite" "$SQL" -o "$SHM/c.o" 2>&1 | tail -16
taskset -c 2 perf stat -r 7 -e cycles:u,ic_cache_fill_l2:u,L1-dcache-load-misses:u,dTLB-load-misses:u,iTLB-load-misses:u,cache-misses:u -- "$WF" -c -w -I"$CORPUS/sqlite" "$SQL" -o "$SHM/c.o" 2>&1 | tail -12
echo "== perf metric groups"
perf list metricgroup 2>/dev/null | head -40
taskset -c 2 perf stat -M PipelineL1 -- "$WF" --bench-warm 20 "$SQL" "$SHM/w.o" -I"$CORPUS/sqlite" 2>&1 | tail -14
taskset -c 2 perf stat -M PipelineL2 -- "$WF" --bench-warm 20 "$SQL" "$SHM/w.o" -I"$CORPUS/sqlite" 2>&1 | tail -16
echo "== perf stat warm 20 (per-iter = /21)"
taskset -c 2 perf stat -e cycles:u,cycles:k,instructions:u,branches:u,branch-misses:u,ic_cache_fill_l2:u -- "$WF" --bench-warm 20 "$SQL" "$SHM/w.o" -I"$CORPUS/sqlite" 2>&1 | tail -12
cat /proc/loadavg
echo M1_DONE
