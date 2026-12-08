#!/bin/bash
# prof32b.sh OUT VARIANT...: precise per-symbol and per-address samples of benchmark-ir --only verify --instructions 32.
cd ~/buster-fast-bench/3449-claude-epic || exit 1
out=$1; shift
mkdir -p $out
for v in "$@"; do
    taskset -c 2 perf record -q -e cycles:pp -c 100003 -o /dev/shm/claude-epic-3449-$v.data ./compiler-$v benchmark-ir --only verify --instructions 32 > $out/run-$v.txt 2> $out/err-$v.txt
    perf report -i /dev/shm/claude-epic-3449-$v.data --sort symbol --stdio -n 2>/dev/null | grep -v "^#" | grep -v "^$" | head -30 > $out/samples-$v.txt
    perf script -i /dev/shm/claude-epic-3449-$v.data -F ip,sym 2>/dev/null | sort | uniq -c | sort -rn | head -400 > $out/ips-$v.txt
    rm -f /dev/shm/claude-epic-3449-$v.data
done
echo done > $out/done
