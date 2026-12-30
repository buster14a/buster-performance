#!/bin/bash
# bcount.sh CORPUS LEVEL DRIVER: callgrind's instruction count of one batch
S=/tmp/claude-0/s/848741719886/scratchpad; d=$(mktemp -d /dev/shm/bi/XXXX); cd $d
if [ $1 = lua ]; then a=(-w -I. -DLUA_USE_LINUX -I/tmp/wf-inputs/lua/src -c $(ls /tmp/wf-inputs/lua/src/*.c | grep -v '/lua.c\|/luac.c')); else mapfile -t a < $S/ar/args-$1; fi
n=$(valgrind --tool=callgrind --callgrind-out-file=/dev/null $3 $2 "${a[@]}" 2>&1 | sed -n 's/.*Collected : //p'); echo "$1 $2 $(basename $(dirname $3)) $n"; rm -rf $d
