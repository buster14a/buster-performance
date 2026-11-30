#!/usr/bin/env bash
# Compile time again for head3 (the guard reads r's block first): head3 is base with head3.patch, built as step 1
# builds; its speedtest1 object must be head's bytes; then measure-compile as compile.sh, base the reference.
set -u
. $(dirname $0)/common.sh
cd $W || exit 1
rm -rf head3 && git clone -q base head3 && git -C head3 checkout -q $(git -C base rev-parse HEAD) && git -C head3 apply $W/head3.patch
echo "head3 $(git -C head3 rev-parse HEAD) + head3.patch $(sha256sum $W/head3.patch | cut -d' ' -f1)" >> revisions.txt
$L timeout -k 5 1500 bash -c "cd $W/head3 && BUSTER_HOST_ARCH=znver5 ./build.sh --config Release > $W/build-head3.log 2>&1"
log "head3 compiler exit $? sha256 $(sha256sum $W/head3/build/compiler | cut -d' ' -f1)"
unset CPATH C_INCLUDE_PATH
mkdir -p obj-head3
$L timeout -k 5 600 bash -c "cd $W/obj-head3 && $W/head3/build/compiler --tier1 -fno-asynchronous-unwind-tables --tier1-report $SQLFLAGS -I$I/sqlite -c -o speedtest1.o $I/st/speedtest1-unity.c > speedtest1.report 2>&1"
cmp obj-head/speedtest1.o obj-head3/speedtest1.o && log "head3 speedtest1 object is head's" || log "head3 speedtest1 object DIFFERS from head's"
mkdir -p compile3 && cd compile3
$L timeout -k 5 900 bash -c "cat /proc/loadavg; taskset -c 2 $W/head3/build/compiler measure-compile --runs 21 --reference $W/base/build/compiler -- --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c $I/sqlite/sqlite3.c" > sqlite3.txt 2>&1
log "compile3 sqlite3 exit $?"
$L timeout -k 5 600 bash -c "cat /proc/loadavg; taskset -c 2 $W/head3/build/compiler measure-compile --runs 41 --reference $W/base/build/compiler -- --tier1 --lanes 1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $I/lua/lua-5.4.8/src/lvm.c" > lvm.txt 2>&1
log "compile3 lvm exit $?"
log "compile3 done"
