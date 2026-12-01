#!/usr/bin/env bash
# compile4.sh: compile time of the branch's third head (compiler-head3, tier1_cfg_definition_stores with lookups) against
# main's (compiler-base), and the control: compiler-toggle2, the same code built with BUSTER_TIER1_DEFINITION_STORES_TOGGLE,
# against itself without the rule (toggle2-off, a C launcher setting BUSTER_DEFINITION_STORES_OFF). sqlite3.c (21 runs) and
# lvm.c (41), --tier1 --lanes 1, pinned to CPU 2, one hold.
set -u
. $(dirname $0)/common.sh
unset CPATH C_INCLUDE_PATH
mkdir -p $W/compile4 && cd $W/compile4 || exit 1
cc -O2 -DTOGGLE="\"$W/compiler-toggle2\"" -o $W/toggle2-off $W/off.c || exit 1
chmod +x $W/compiler-head3 $W/compiler-toggle2
$L timeout -k 5 1500 bash -c "head -1 /var/lib/buster-9700x/owner; cat /proc/loadavg; for c in head3 toggle2; do R=$W/compiler-base; [ \$c = toggle2 ] && R=$W/toggle2-off; taskset -c 2 $W/compiler-\$c measure-compile --runs 21 --reference \$R -- --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c $I/sqlite/sqlite3.c > sqlite3-\$c.txt 2>&1; taskset -c 2 $W/compiler-\$c measure-compile --runs 41 --reference \$R -- --tier1 --lanes 1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $I/lua/lua-5.4.8/src/lvm.c > lvm-\$c.txt 2>&1; done"
echo "$(date -u +%FT%TZ) compile4 exit $?" >> $W/chain.log
