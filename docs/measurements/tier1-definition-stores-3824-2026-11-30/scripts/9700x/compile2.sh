#!/usr/bin/env bash
# Step 3: compile time, --tier1 --lanes 1 -c of sqlite3.c (21 runs) and lvm.c (41) by head's measure-compile with base as
# its reference, pinned to CPU 2, both inputs one hold. The compilers are BUSTER_HOST_ARCH=vector Release builds (CI's host
# target; a znver5 build bakes its tables by running itself, which the cloud container can't), BUSTER_DEBUG_INFO=0,
# made in the cloud container with CI's toolchain, compiler-*.sha256.
set -u
. $(dirname $0)/common.sh
unset CPATH C_INCLUDE_PATH
mkdir -p $W/compile2 && cd $W/compile || exit 1
chmod +x $W/compiler-base $W/compiler-head2
$W/compiler-head2 --version > /dev/null || exit 1
$L timeout -k 5 1200 bash -c "head -1 /var/lib/buster-9700x/owner; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -5; cat /proc/loadavg; taskset -c 2 $W/compiler-head2 measure-compile --runs 21 --reference $W/compiler-base -- --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c $I/sqlite/sqlite3.c > sqlite3.txt 2>&1; taskset -c 2 $W/compiler-head2 measure-compile --runs 41 --reference $W/compiler-base -- --tier1 --lanes 1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $I/lua/lua-5.4.8/src/lvm.c > lvm.txt 2>&1"
echo "$(date -u +%FT%TZ) compile2 exit $?" >> $W/chain.log
