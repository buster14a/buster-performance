#!/bin/bash
# usage: run.sh sqlite|lua|musl  (one paired comparison, one lock hold)
set -euo pipefail
D=$(cd "$(dirname "$0")" && pwd); C=$D/corpus; S=/dev/shm/5855-claude; mkdir -p $S; cd $S
M=$C/libc/musl; G=$C/musl-generated/obj
case $1 in
sqlite) a="-w -I$C/sqlite -c $C/sqlite/sqlite3.c -o $S/s.o"; b=$(stat -c %s $C/sqlite/sqlite3.c); r=25;;
lua) f=$(ls $D/lua/src/*.c | grep -v /luac.c); a="-w -DLUA_USE_POSIX -c $f"; b=$(cat $f | wc -c); r=61;;
musl) f=$(sed "s|^|$C/libc/musl/|" $D/musl.list); a="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$G/src/internal -I$M/src/include -I$M/src/internal -I$G/include -I$M/include -c $f"; b=$(cat $f | wc -c); r=25;;
esac
cat /proc/loadavg
$D/base $a; $D/head $a
timeout 110 $D/wf_bench --reps $r --bytes $b --copies 4 --copy-dir /dev/shm --raw $D/$1.raw --pair -- base $D/base $a ::: head $D/head $a > $D/$1.txt 2>&1 || { tail -5 $D/$1.txt | cut -c1-300; exit 1; }
cat /proc/loadavg
