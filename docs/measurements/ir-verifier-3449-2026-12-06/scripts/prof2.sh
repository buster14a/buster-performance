#!/bin/bash
cd ~/buster-fast-bench/3449-claude-fable || exit 1
for v in "$@"; do
    taskset -c 2 perf record -q -e cycles:u -c 100003 -o prof2-$v.data ./compiler-$v benchmark-ir --only verify --instructions 8192 > prof2-$v.txt 2>&1
    perf report -i prof2-$v.data --stdio --no-children 2>/dev/null | grep -v "^#" | grep -v "^$" | head -8 > prof2-$v.report
    perf annotate -i prof2-$v.data --stdio -s ir_check_rows.buster_split 2>/dev/null | grep -v "^\s*$" | xz -9 > prof2-$v.annotate.xz
done
echo done > prof2.status
