#!/bin/bash
# prof6.sh: cycles profiles of speedtest1's compile by z-knob2, --tier1 against policy 1 (the forward column alone),
# 8 compiles each, sampled below the throttle limit. One hold.
set -uo pipefail
D=$HOME/buster-fast-bench/2826-claude-f6fq0o
export EXCLUSIVE_OWNER=claude-2826-f6fq0o EXCLUSIVE_TITLE="Memory value numbering: profile of the forward column's downstream cost (#2826)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
X=$HOME/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
ST="--tier1 --lanes 1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$sqlite -I$D/inputs -c $D/inputs/speedtest1-unity.c"
OUT=$D/prof6
mkdir -p $OUT
until [ -f $D/run5/done ] || grep -q failed $D/run5.log 2>/dev/null; do sleep 20; done
$X timeout -k 5 600 bash -c "cd $OUT; for p in none 1; do opt=''; [ \$p = 1 ] && opt='--tier1-memory-policy=1'; perf record -q -e cycles:u -c 200003 -o $OUT/cycles-\$p.data -- bash -c \"for i in 1 2 3 4 5 6 7 8; do taskset -c 2 $D/z-knob2 \$opt $ST -o /dev/shm/2826-p.o; done\" > /dev/null 2>&1; perf report -i $OUT/cycles-\$p.data --no-children --sort sym -q 2>/dev/null | head -80 > $OUT/top-\$p.txt; perf script -i $OUT/cycles-\$p.data -F ip 2>/dev/null | sort | uniq -c | sort -rn > $OUT/ips-\$p.txt; done; rm -f /dev/shm/2826-p.o"
echo prof6 done > $OUT/done
