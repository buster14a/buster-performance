#!/usr/bin/env bash
# profile.sh: perf record -e instructions:u of base's and head2's --tier1 --lanes 1 sqlite3.c compiles, five each, one hold.
set -u
. $(dirname $0)/common.sh
mkdir -p $W/profile && cd $W/profile || exit 1
$L timeout -k 5 900 bash -c "for t in base head2; do C=$W/compiler-\$t; [ \$t = base ] && C=$W/compiler-base; for k in 1 2 3; do taskset -c 2 perf record -q -e instructions:u -c 100003 -o \$t-\$k.data \$C --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c -o /tmp/claude3824p.o $I/sqlite/sqlite3.c > /dev/null 2>&1; done; done"
for t in base head2; do for k in 1 2 3; do perf report -q -i $t-$k.data --sort symbol --stdio 2>/dev/null | head -400 > $t-$k.txt; done; done
echo "$(date -u +%FT%TZ) profile exit" >> $W/chain.log
