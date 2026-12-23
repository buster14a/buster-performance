#!/bin/bash
# abba-lua.sh: Lua alone, arms main head head-2 main-2 (8 fresh copies each), so that an arm's place in the round cancels; one hold.
cd ~/buster-fast-bench/5968-claude; o=$PWD/out; u=$(ls $PWD/wavefront-inputs/lua/src/*.c | grep -v luac.c); f="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"; mkdir -p /dev/shm/a5968/o /dev/shm/a5968/c
cat /proc/loadavg
for n in "$@"; do echo "== p$n"; b="$o/base/p$n/buster-wf-cc -w $f -c $u"; h="$o/head/p$n/buster-wf-cc -w $f -c $u"
timeout 60 $o/wf_bench --cpu 2 --reps 25 --repeat 2 --sibling-max 2 --bytes 0 -C /dev/shm/a5968/o --copies 8 --copy-dir /dev/shm/a5968/c --pair -- main $b ::: head $h ::: head-2 $h ::: main-2 $b | grep -E 'after itself mean|^control|FAIL|error'; done
rm -rf /dev/shm/a5968; cat /proc/loadavg
