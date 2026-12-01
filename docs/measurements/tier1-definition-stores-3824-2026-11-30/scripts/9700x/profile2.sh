#!/usr/bin/env bash
# profile2.sh: perf record -e instructions:u of compiler-toggle's --tier1 --lanes 1 sqlite3.c compile with the rule (on)
# and without it (BUSTER_DEFINITION_STORES_OFF, off), three each, one hold; per-symbol sample counts in *.n.
set -u
. $(dirname $0)/common.sh
mkdir -p $W/profile2 && cd $W/profile2 || exit 1
C=$W/compiler-toggle
$L timeout -k 5 900 bash -c "for k in 1 2 3; do taskset -c 2 perf record -q -e instructions:u -c 1000003 -o on-\$k.data $C --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c -o /tmp/claude3824p.o $I/sqlite/sqlite3.c > /dev/null 2>&1; BUSTER_DEFINITION_STORES_OFF=1 taskset -c 2 perf record -q -e instructions:u -c 1000003 -o off-\$k.data $C --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c -o /tmp/claude3824p.o $I/sqlite/sqlite3.c > /dev/null 2>&1; done"
for t in on off; do for k in 1 2 3; do perf report -q -n -i $t-$k.data --sort symbol --stdio 2>/dev/null | awk '{print $1, $2, $4}' > $t-$k.n; done; done
echo "$(date -u +%FT%TZ) profile2 exit" >> $W/chain.log
