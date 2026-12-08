#!/bin/bash
# prof2.sh NAME...: precise-sample profiles of each compiler on sqlite3-gcc: symbols, and asm_parse_source's instructions.
cd ~/buster-fast-bench/3452-claude-epic || exit 1
export EXCLUSIVE_OWNER=claude-epic-3452 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3452
L=~/buster-fast-bench/exclusive.sh
mkdir -p prof2; rm -f prof2.status
for n in "$@"; do
    $L timeout -k 5 120 perf record -q -e cycles:pp -c 100003 -o prof2/$n.data taskset -c 2 ./compiler-$n benchmark-assembler --input inputs/sqlite3-gcc.s > prof2/$n-run.txt 2>&1
    perf report -i prof2/$n.data --stdio --no-children -n 2>/dev/null | grep -v '^#' | grep -v '^$' | head -40 > prof2/$n-symbols.txt
    for f in asm_parse_source asm_token_marks asm_cache_registers; do
        perf annotate -i prof2/$n.data $f --stdio 2>/dev/null | grep -E '^ +[0-9]+\.[0-9]+ ' | sort -rn | head -40 > prof2/$n-$f-asm.txt
    done
done
echo done > prof2.status
