#!/bin/bash
# pair.sh LOAD REPS: base, head and base again on one load at the eight pads, in one hold.
cd ~/buster-fast-bench/5590-claude; D=$PWD; l=$1 r=$2
I=$D/inputs/corpus; H="-nostdinc -isystem $I/headers/usr/lib/clang/23/include -isystem $I/headers/usr/include"
L=$(ls $D/inputs/lua/src/*.c | grep -v /luac.c | tr "\n" " "); [ $(wc -w <<<"$L") = 33 ] || exit 2
Mu=$(LC_ALL=C; { ls $I/libc/musl/src/*/x86_64/*.c; ls $I/libc/musl/src/*/*.c; } | awk -F/ '!s[$NF]++' | tr "\n" " "); [ $(wc -w <<<"$Mu") = 1336 ] || { wc -w <<<"$Mu"; exit 2; }
m=$I/libc/musl; Mi="-I$m/arch/x86_64 -I$m/arch/generic -I$I/musl-generated/obj/src/internal -I$m/src/include -I$m/src/internal -I$I/musl-generated/obj/include -I$m/include"
O=/dev/shm/5590; mkdir -p $O/l $O/m raw; w=$O
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; cat /proc/loadavg; date +%T
case $l in
sqlite) a="-DSQLITE_THREADSAFE=0 -w $H -c $I/sqlite/sqlite3.c -o $O/s.o";;
shell) a="-w $H -I$I/sqlite -c $I/sqlite/shell.c -o $O/sh.o";;
lua) a="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -w $H -c $L"; w=$O/l;;
musl) a="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 $Mi -c $Mu"; w=$O/m;;
esac
cd $w
for n in ${PADS:-0 528 1056 1584 2112 2640 3168 3696}; do
  echo "== $l p$n"
  $D/bin/wf_bench --cpu 2 --reps $r --copies 4 --copy-dir /dev/shm --raw $D/raw/$l-p$n.raw --pair -- base $D/bin/base$n $a ::: head $D/bin/head$n $a ::: base-again $D/bin/base$n $a | grep "copies |\|control |\|FAIL" || echo FAIL
done
for b in base head; do rm -rf $O/$b; mkdir -p $O/$b; done
for b in base head; do cd $w; $D/bin/${b}0 $a; if [ $l = sqlite ] || [ $l = shell ]; then cp $O/*.o $O/$b/; else cp $w/*.o $O/$b/; fi; done
diff -r $O/base $O/head && echo "objects identical: $(ls $O/head | wc -l)"
for b in base head; do echo "== $l $b counters"; taskset -c 2 perf stat -r 10 -x, -e instructions:u,branch-misses:u $D/bin/${b}0 $a 2>&1; done
date +%T; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
rm -rf $O
