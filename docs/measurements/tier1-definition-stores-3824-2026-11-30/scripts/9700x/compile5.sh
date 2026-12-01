#!/usr/bin/env bash
# compile5.sh: compiler-toggle3 (the branch's rule with BUSTER_TIER1_DEFINITION_STORES_TOGGLE, and a dry mode that finds the
# rule's values but changes no fragment) on sqlite3.c (21 runs) and lvm.c (41), --tier1 --lanes 1, against itself dry
# (toggle3-dry) and without the rule (toggle3-off), C launchers setting the variables; pinned to CPU 2, one hold.
set -u
. $(dirname $0)/common.sh
unset CPATH C_INCLUDE_PATH
mkdir -p $W/compile5 && cd $W/compile5 || exit 1
cc -O2 -DTOGGLE="\"$W/compiler-toggle3\"" -DNAME="\"BUSTER_DEFINITION_STORES_DRY\"" -o $W/toggle3-dry $W/launch.c || exit 1
cc -O2 -DTOGGLE="\"$W/compiler-toggle3\"" -DNAME="\"BUSTER_DEFINITION_STORES_OFF\"" -o $W/toggle3-off $W/launch.c || exit 1
chmod +x $W/compiler-toggle3
$L timeout -k 5 1500 bash -c "head -1 /var/lib/buster-9700x/owner; cat /proc/loadavg; taskset -c 2 $W/compiler-toggle3 measure-compile --runs 21 --reference $W/toggle3-dry --reference $W/toggle3-off -- --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c $I/sqlite/sqlite3.c > sqlite3.txt 2>&1; taskset -c 2 $W/compiler-toggle3 measure-compile --runs 41 --reference $W/toggle3-dry --reference $W/toggle3-off -- --tier1 --lanes 1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $I/lua/lua-5.4.8/src/lvm.c > lvm.txt 2>&1"
echo "$(date -u +%FT%TZ) compile5 exit $?" >> $W/chain.log
