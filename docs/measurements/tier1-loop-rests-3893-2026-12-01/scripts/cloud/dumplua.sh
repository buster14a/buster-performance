#!/bin/bash
# dumplua.sh COMPILER FILE.c OUT.dump BLOCKS: a Lua unit's allocation dumps of functions with exactly BLOCKS... (>= BLOCKS)
I=/home/user/work/inputs; cc=$(readlink -f "$1"); out=$(readlink -f "$3"); rm -f "$out"; d=$(mktemp -d)
BUSTER_TIER1_DUMP_BLOCKS=$4 BUSTER_TIER1_DUMP_FILE=$out BUSTER_TIER1_DUMP_HINTS=1 $cc --tier1 --lanes 1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c -o $d/x.o $I/lua/lua-5.4.8/src/$2
rm -rf $d
