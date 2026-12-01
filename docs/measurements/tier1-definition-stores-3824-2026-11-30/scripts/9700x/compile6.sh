#!/usr/bin/env bash
# compile6.sh: the fourth head (compiler-head4, 932b30a7: only the cut intervals visited) against main's (compiler-base), and
# its control: compiler-toggle4, the same code built with BUSTER_TIER1_DEFINITION_STORES_TOGGLE, against itself without the
# rule (toggle4-off, a C launcher). sqlite3.c (21 runs) and lvm.c (41), --tier1 --lanes 1, pinned to CPU 2, one hold.
set -u
. $(dirname $0)/common.sh
unset CPATH C_INCLUDE_PATH
mkdir -p $W/compile6 && cd $W/compile6 || exit 1
cc -O2 -DTOGGLE="\"$W/compiler-toggle4\"" -DNAME="\"BUSTER_DEFINITION_STORES_OFF\"" -o $W/toggle4-off $W/launch.c || exit 1
chmod +x $W/compiler-head4 $W/compiler-toggle4
$L timeout -k 5 1500 bash -c "head -1 /var/lib/buster-9700x/owner; cat /proc/loadavg; for c in head4 toggle4; do R=$W/compiler-base; [ \$c = toggle4 ] && R=$W/toggle4-off; taskset -c 2 $W/compiler-\$c measure-compile --runs 21 --reference \$R -- --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c $I/sqlite/sqlite3.c > sqlite3-\$c.txt 2>&1; taskset -c 2 $W/compiler-\$c measure-compile --runs 41 --reference \$R -- --tier1 --lanes 1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $I/lua/lua-5.4.8/src/lvm.c > lvm-\$c.txt 2>&1; done"
echo "$(date -u +%FT%TZ) compile6 exit $?" >> $W/chain.log
