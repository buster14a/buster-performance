#!/usr/bin/env bash
# Compile time again for head2 (head with the rebase out of line): head2 is base with head2.patch, built as step 1
# builds; its speedtest1 object must be head's bytes; then measure-compile as compile.sh, base the reference.
set -u
. $(dirname $0)/common.sh
cd $W || exit 1
rm -rf head2 && git clone -q base head2 && git -C head2 checkout -q $(git -C base rev-parse HEAD) && git -C head2 apply $W/head2.patch
echo "head2 $(git -C head2 rev-parse HEAD) + head2.patch $(sha256sum $W/head2.patch | cut -d' ' -f1)" >> revisions.txt
$L timeout -k 5 1500 bash -c "cd $W/head2 && BUSTER_HOST_ARCH=znver5 ./build.sh --config Release > $W/build-head2.log 2>&1"
log "head2 compiler exit $? sha256 $(sha256sum $W/head2/build/compiler | cut -d' ' -f1)"
unset CPATH C_INCLUDE_PATH
mkdir -p obj-head2
$L timeout -k 5 600 bash -c "cd $W/obj-head2 && $W/head2/build/compiler --tier1 -fno-asynchronous-unwind-tables --tier1-report $SQLFLAGS -I$I/sqlite -c -o speedtest1.o $I/st/speedtest1-unity.c > speedtest1.report 2>&1"
cmp obj-head/speedtest1.o obj-head2/speedtest1.o && log "head2 speedtest1 object is head's" || log "head2 speedtest1 object DIFFERS from head's"
mkdir -p compile2 && cd compile2
$L timeout -k 5 900 bash -c "cat /proc/loadavg; taskset -c 2 $W/head2/build/compiler measure-compile --runs 21 --reference $W/base/build/compiler -- --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c $I/sqlite/sqlite3.c" > sqlite3.txt 2>&1
log "compile2 sqlite3 exit $?"
$L timeout -k 5 600 bash -c "cat /proc/loadavg; taskset -c 2 $W/head2/build/compiler measure-compile --runs 41 --reference $W/base/build/compiler -- --tier1 --lanes 1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $I/lua/lua-5.4.8/src/lvm.c" > lvm.txt 2>&1
log "compile2 lvm exit $?"
log "compile2 done"
