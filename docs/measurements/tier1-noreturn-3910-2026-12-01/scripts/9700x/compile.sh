#!/usr/bin/env bash
# compile.sh (#3824's, two compilers): head (compiler-head) against main (compiler-base), measure-compile's Williams
# design, --tier1 --lanes 1, pinned to CPU 2, one hold: speedtest1-unity.c (21 runs) and Lua's lvm.c (41). The compilers
# come as znver5 Release builds' compiler.link from a cloud container (link-*), whose tables are baked here, in the same
# hold, first.
set -u
. $(dirname $0)/common.sh
unset CPATH C_INCLUDE_PATH
mkdir -p $W/compile && cd $W/compile || exit 1
$L timeout -k 5 900 bash -c "for c in base head; do (cd $W && chmod +x link-\$c && ./link-\$c bake-tables compiler-\$c && chmod +x compiler-\$c && ./compiler-\$c --version > /dev/null) || { echo \"compiler-\$c failed\"; exit 1; }; done; (cd $W && sha256sum link-base link-head compiler-base compiler-head > compilers.sha256); head -1 /var/lib/buster-9700x/owner; cat /proc/loadavg; taskset -c 2 $W/compiler-head measure-compile --runs 21 --reference $W/compiler-base -- --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$I/sqlite -I$I/st -c $I/st/speedtest1-unity.c > speedtest1.txt 2>&1; taskset -c 2 $W/compiler-head measure-compile --runs 41 --reference $W/compiler-base -- --tier1 --lanes 1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $I/lua/lua-5.4.8/src/lvm.c > lvm.txt 2>&1" > hold.txt 2>&1
echo "$(date -u +%FT%TZ) compile exit $?" >> $W/chain.log
