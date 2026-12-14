#!/bin/bash
# perf1.sh: benchmark-import's user instructions by symbol, main and head2 (one sample every 20,011).
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='lazy archive index' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
mkdir -p p1
for v in main head2; do
    ~/buster-fast-bench/exclusive.sh perf record -q -e instructions:u -c 20011 -o p1/$v.data taskset -c 2 ./compiler-$v benchmark-import > p1/$v.out 2>&1
    perf report -i p1/$v.data --sort symbol --stdio 2>/dev/null | grep -v '^#' | grep -v '^$' | head -60 > p1/$v.txt
    perf report -i p1/$v.data --sort symbol --stdio -n 2>/dev/null | grep -v '^#' | grep -v '^$' | head -60 > p1/$v-n.txt
done
echo done > p1/done
