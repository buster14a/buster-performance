#!/bin/bash
# pair.sh REPS COPIES PADS... : base against head at each pad on sqlite3.c, shell.c, Lua's 33 units and musl's 1,336
cd ~/buster-fast-bench/5836-claude; reps=$1 copies=$2; shift 2
D=$PWD; I=$D/inputs/corpus; H="-nostdinc -isystem $I/headers/usr/lib/clang/23/include -isystem $I/headers/usr/include"
L=$(sed "s#^.*/inputs/#$D/inputs/#" ../5723-opencode-deepseek/inputs/lua33.list | tr '\n' ' ')
Mu=$(sed "s#^.*/inputs/#$D/inputs/#" ../5723-opencode-deepseek/inputs/musl1336.list | tr '\n' ' ')
m=$I/libc/musl; Mi="-I$m/arch/x86_64 -I$m/arch/generic -I$I/musl-generated/obj/src/internal -I$m/src/include -I$m/src/internal -I$I/musl-generated/obj/include -I$m/include"
O=/dev/shm/5836; mkdir -p $O/{l,m} raw raw${RAW:-}
for n in "$@"; do for l in ${LOADS:-sqlite shell lua musl}; do
 r=$reps; case $l in
 sqlite) a="-DSQLITE_THREADSAFE=0 -w $H -c $I/sqlite/sqlite3.c -o $O/s.o"; w=$O;;
 shell) a="-w $H -I$I/sqlite -c $I/sqlite/shell.c -o $O/sh.o"; w=$O;;
 lua) a="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -w $H -c $L"; w=$O/l;;
 musl) a="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 $Mi -c $Mu"; w=$O/m; r=$((reps/2));; esac
 cd $w; echo "== $l p$n"; $D/bin/wf_bench --reps $r --copies $copies --copy-dir /dev/shm --raw $D/raw${RAW:-}/$l-p$n.raw --pair -- base $D/bin/base$n $a ::: main $D/bin/main$n $a ::: head $D/bin/head$n $a | grep "copies |\|control |\|FAIL"; cd $D
done; done
