#!/bin/bash
# buster#3767: where --tier1's extra user instructions are. perf record of retired user instructions every 250,007
# (about 48,000 samples a second, under benchpress's 63,300 cap, so nothing is throttled), 10 speedtest1 compiles by
# each build interleaved, pinned to CPU 2 in one hold of the 9700X lock; the reports, by symbol, run after the hold.
set -u
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3767 EXCLUSIVE_TITLE="GitHub issue #3767" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3767
sqlite_flags="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -Iinputs/sqlite -Iinputs"
rm -rf attr2 && mkdir -p attr2
~/buster-fast-bench/exclusive.sh bash -c "
    for i in 0 1 2 3 4 5 6 7 8 9; do
        for v in base head2; do
            perf record -q -e instructions:u -c 250007 -o attr2/\$v-\$i.data taskset -c 2 ./\$v/compiler --tier1 --lanes 1 -fno-asynchronous-unwind-tables $sqlite_flags -c -o /tmp/3767-attr.o inputs/speedtest1-unity.c
        done
    done
    rm -f /tmp/3767-attr.o
" > attribute2.log 2>&1
for f in attr2/*.data; do
    perf report -i $f --stdio --sort sym -F sample,sym 2>/dev/null | grep -v "^#" | grep -v "^$" > ${f%.data}.txt
done
echo done >> attribute2.log
