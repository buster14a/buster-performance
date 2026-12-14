#!/usr/bin/env bash
# profile3.sh: perf record -e instructions:u -c 20011 of compiler-toggle2's --tier1 --lanes 1 sqlite3.c compile with the
# rule (on) and without it (off), alternating, twenty each, one hold; per-symbol sample counts in *.n.
set -u
. $(dirname $0)/common.sh
mkdir -p $W/profile3 && cd $W/profile3 || exit 1
C=$W/compiler-toggle2
$L timeout -k 5 1500 bash -c "for k in \$(seq 1 20); do taskset -c 2 perf record -q -e instructions:u -c 20011 -o on-\$k.data $C --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c -o /tmp/claude3824p.o $I/sqlite/sqlite3.c > /dev/null 2>&1; BUSTER_DEFINITION_STORES_OFF=1 taskset -c 2 perf record -q -e instructions:u -c 20011 -o off-\$k.data $C --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c -o /tmp/claude3824p.o $I/sqlite/sqlite3.c > /dev/null 2>&1; done"
for t in on off; do for k in $(seq 1 20); do perf report -q -n -i $t-$k.data --sort symbol --stdio 2>/dev/null | awk '{print $1, $2, $4}' > $t-$k.n; done; done
rm -f *.data
echo "$(date -u +%FT%TZ) profile3 exit" >> $W/chain.log
