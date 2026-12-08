#!/bin/bash
# prof32.sh OUT VARIANT...: per-symbol cycles of benchmark-ir --only verify --instructions 32.
cd ~/buster-fast-bench/3449-claude-epic || exit 1
out=$1; shift
mkdir -p $out
for r in 0 1; do
for v in "$@"; do
    taskset -c 2 perf record -q -e cycles:u -c 200003 -o /dev/shm/claude-epic-3449-$v.data ./compiler-$v benchmark-ir --only verify --instructions 32 > $out/run-$v-$r.txt 2>&1
    perf report -i /dev/shm/claude-epic-3449-$v.data --sort symbol --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | head -40 > $out/report-$v-$r.txt
    perf report -i /dev/shm/claude-epic-3449-$v.data --sort symbol --stdio -n 2>/dev/null | grep -v "^#" | grep -v "^$" | head -40 > $out/samples-$v-$r.txt
    rm -f /dev/shm/claude-epic-3449-$v.data
done
done
echo done > $out/done
