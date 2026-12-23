#!/bin/bash
# abba2.sh DRIVER OLEVEL CORPUS REPS PADS...: arms main head head-2 main-2, 8 fresh copies each, so that an arm's place in the round cancels
cd ~/buster-fast-bench/5968-claude; o=$PWD/out; w=$PWD/wavefront-inputs; d=$1; O=$2; c=$3; r=$4; shift 4; rm -rf /dev/shm/a5968; mkdir -p /dev/shm/a5968/o /dev/shm/a5968/c; [ $O = - ] && O=
case $c in lua) a="$O -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $(ls $w/lua/src/*.c | grep -v luac.c)";; sqlite) a="$O -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$w/corpus/sqlite -c $w/corpus/sqlite/sqlite3.c";; ctest) a="$O -w -c $(ls $w/c-testsuite/tests/single-exec/*.c)";; esac
cat /proc/loadavg
for n in "$@"; do echo "== $d $O $c p$n"; timeout 110 $o/wf_bench --cpu 2 --reps $r --repeat 2 --sibling-max 2 --bytes 0 -C /dev/shm/a5968/o --copies 8 --copy-dir /dev/shm/a5968/c --pair -- main $o/base/p$n/$d $a ::: head $o/head/p$n/$d $a ::: head-2 $o/head/p$n/$d $a ::: main-2 $o/base/p$n/$d $a 2>&1 | grep -E 'after itself mean|^control|FAIL|rror'; done
rm -rf /dev/shm/a5968; cat /proc/loadavg
