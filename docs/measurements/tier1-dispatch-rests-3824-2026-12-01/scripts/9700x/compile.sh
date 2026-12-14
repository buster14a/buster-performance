#!/usr/bin/env bash
# compile.sh: head (compiler-head) against main (compiler-base), and the control: compiler-toggle, head built with
# BUSTER_TIER1_DISPATCH_RESTS_TOGGLE, against itself with BUSTER_DISPATCH_RESTS_OFF set (toggle-off, a C launcher), which
# turns the rule and the 64-value slot webs off. sqlite3.c (21 runs) and lvm.c (41), --tier1 --lanes 1, pinned to CPU 2,
# one hold. The compilers come as znver5 Release builds' compiler.link from a cloud container (link-*), whose tables are
# baked here, in the same hold, first.
set -u
. $(dirname $0)/common.sh
unset CPATH C_INCLUDE_PATH
mkdir -p $W/compile && cd $W/compile || exit 1
cc -O2 -DTOGGLE="\"$W/compiler-toggle\"" -DNAME="\"BUSTER_DISPATCH_RESTS_OFF\"" -o $W/toggle-off $W/launch.c || exit 1
$L timeout -k 5 1500 bash -c "for c in base head toggle; do (cd $W && chmod +x link-\$c && ./link-\$c bake-tables compiler-\$c && chmod +x compiler-\$c && ./compiler-\$c --version > /dev/null) || { echo \"compiler-\$c failed\"; exit 1; }; done; (cd $W && sha256sum compiler-base compiler-head compiler-toggle > compilers.sha256); head -1 /var/lib/buster-9700x/owner; cat /proc/loadavg; for c in head toggle; do R=$W/compiler-base; [ \$c = toggle ] && R=$W/toggle-off; taskset -c 2 $W/compiler-\$c measure-compile --runs 21 --reference \$R -- --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c $I/sqlite/sqlite3.c > sqlite3-\$c.txt 2>&1; taskset -c 2 $W/compiler-\$c measure-compile --runs 41 --reference \$R -- --tier1 --lanes 1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $I/lua/lua-5.4.8/src/lvm.c > lvm-\$c.txt 2>&1; done" > hold.txt 2>&1
echo "$(date -u +%FT%TZ) compile exit $?" >> $W/chain.log
