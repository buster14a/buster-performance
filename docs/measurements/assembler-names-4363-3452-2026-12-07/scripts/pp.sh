#!/bin/bash
# pp.sh: where main's assembler spends its parse, by source line, with precise samples (IBS through cycles:pp), on
# sqlite3 by gcc -O2 and by gcc -O2 -g. Waits for dn.sh. Each run is under the lock on CPU 2.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
while [ ! -f dn.done ]; do sleep 20; done
export EXCLUSIVE_OWNER=claude-fable-4363 EXCLUSIVE_TITLE='assembler parse profile' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4363
L=~/buster-fast-bench/exclusive.sh
mkdir -p pp
for c in d1; do
    for i in sqlite3-gcc sqlite3-gcc-g; do
        $L perf record -q -e cycles:pp -c 100003 -o pp/$c-$i.data taskset -c 2 ./compiler-$c assemble -o pp/perf.o inputs/$i.s > pp/run-$c-$i.txt 2>&1
        echo "record $c $i: $?" >> pp/status
        perf report -i pp/$c-$i.data --stdio --no-children -n 2>/dev/null | grep -v '^#' | grep -v '^$' | head -40 > pp/$c-$i-symbols.txt
        perf report -i pp/$c-$i.data --stdio --no-children -n --sort srcline 2>/dev/null | grep -v '^#' | grep -v '^$' | head -150 > pp/$c-$i-lines.txt
        perf report -i pp/$c-$i.data --stdio --no-children -n --sort symbol,srcline 2>/dev/null | grep -v '^#' | grep -v '^$' | head -200 > pp/$c-$i-symbol-lines.txt
    done
done
rm -f pp/*.o pp/*.data
echo done > pp.done
