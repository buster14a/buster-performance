#!/bin/bash
# buster#3767: where --tier1's extra user instructions are. perf record of retired user instructions at a fixed
# period (deterministic input, so each function's samples track its instructions), one speedtest1 compile by each
# build, pinned to CPU 2 in one hold of the 9700X lock. The reports run after the hold.
set -u
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3767 EXCLUSIVE_TITLE="GitHub issue #3767" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3767
sqlite_flags="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -Iinputs/sqlite -Iinputs"
~/buster-fast-bench/exclusive.sh bash -c "
    for v in base head base head; do
        perf record -q -e instructions:u -c 10007 -o perf-\$v.data taskset -c 2 ./\$v/compiler --tier1 --lanes 1 -fno-asynchronous-unwind-tables $sqlite_flags -c -o /tmp/3767-attr.o inputs/speedtest1-unity.c
        cp perf-\$v.data perf-\$v-\$RANDOM.data
    done
    rm -f /tmp/3767-attr.o
" > attribute.log 2>&1
for f in perf-base-*.data perf-head-*.data; do
    perf report -i $f --stdio --sort sym -F overhead,sample,sym 2>/dev/null | grep -v "^#" | grep -v "^$" > ${f%.data}.txt
done
echo done >> attribute.log
