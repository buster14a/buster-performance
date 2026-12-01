#!/usr/bin/env bash
# compile3.sh: the control. compiler-toggle is the branch built with BUSTER_TIER1_DEFINITION_STORES_TOGGLE, whose rule
# BUSTER_DEFINITION_STORES_OFF turns off (toggle-off.sh): its sqlite3.c and lvm.c --tier1 --lanes 1 compiles with the
# rule against the same executable without it, and against main's (compiler-base), pinned to CPU 2, one hold.
set -u
. $(dirname $0)/common.sh
unset CPATH C_INCLUDE_PATH
mkdir -p $W/compile3 && cd $W/compile3 || exit 1
printf '#!/bin/sh\nBUSTER_DEFINITION_STORES_OFF=1 exec %s "$@"\n' $W/compiler-toggle > $W/toggle-off.sh
chmod +x $W/compiler-toggle $W/toggle-off.sh
$L timeout -k 5 1200 bash -c "head -1 /var/lib/buster-9700x/owner; cat /proc/loadavg; taskset -c 2 $W/compiler-toggle measure-compile --runs 21 --reference $W/toggle-off.sh --reference $W/compiler-base -- --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c $I/sqlite/sqlite3.c > sqlite3.txt 2>&1; taskset -c 2 $W/compiler-toggle measure-compile --runs 41 --reference $W/toggle-off.sh --reference $W/compiler-base -- --tier1 --lanes 1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $I/lua/lua-5.4.8/src/lvm.c > lvm.txt 2>&1"
echo "$(date -u +%FT%TZ) compile3 exit $?" >> $W/chain.log
