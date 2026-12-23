#!/bin/bash
# pair.sh DRIVER LOAD REPS PADS: base, head and base again (the A/A control), four fresh copies each, in one hold.
cd ~/buster-fast-bench/6189b-claude; D=$PWD; d=$1 l=$2 r=$3 P=$4; O=/dev/shm/6189b-claude
I=$D/inputs/corpus; H="-nostdinc -isystem $I/headers/usr/lib/clang/23/include -isystem $I/headers/usr/include"; x=
# -O2 defines __OPTIMIZE__, whose glibc headers the frozen set doesn't have: this host's then, for every arm.
[ $d = opt ] && { H=; x=-O2; }
L=$(ls $D/inputs/lua/src/*.c | grep -v /luac.c | tr "\n" " "); [ $(wc -w <<<"$L") = 33 ] || exit 2
Mu=$(LC_ALL=C; { ls $I/libc/musl/src/*/x86_64/*.c; ls $I/libc/musl/src/*/*.c; } | awk -F/ '!s[$NF]++' | tr "\n" " "); [ $(wc -w <<<"$Mu") = 1336 ] || exit 2
# -O2 on all of musl takes 1.4 s: one placement a hold and a quarter of its files, a different one for each of four pads,
# so that nine rounds fit in about 90 s and the eight placements compile every file twice.
if [ $d$l = optmusl ]; then r=9; q=$((P / 528 % 4)); Mu=$(tr " " "\n" <<<"$Mu" | awk -v q=$q 'NF && n++ % 4 == q' | tr "\n" " "); [ $(wc -w <<<"$Mu") = 334 ] || exit 2; fi
m=$I/libc/musl; Mi="-I$m/arch/x86_64 -I$m/arch/generic -I$I/musl-generated/obj/src/internal -I$m/src/include -I$m/src/internal -I$I/musl-generated/obj/include -I$m/include"
R=10
mkdir -p $O/l $O/m raw; w=$O; cat /proc/loadavg; date +%T
case $l in
sqlite) a="$x -DSQLITE_THREADSAFE=0 -w $H -c $I/sqlite/sqlite3.c -o $O/s.o";;
shell) a="$x -w $H -I$I/sqlite -c $I/sqlite/shell.c -o $O/sh.o";;
lua) a="$x -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -w $H -c $L"; w=$O/l;;
musl) a="$x -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 $Mi -c $Mu"; w=$O/m;;
esac
cd $w; $D/bin/$d-head0 $a || { echo FAIL compile; exit 3; }
for n in $P; do
  echo "== $d $l p$n"
  $D/bin/wf_bench --cpu 2 --reps $r --copies 4 --copy-dir /dev/shm --raw $D/raw/$d-$l-p$n.raw --pair -- base $D/bin/$d-base$n $a ::: head $D/bin/$d-head$n $a ::: base-again $D/bin/$d-base$n $a | grep -E "copies|control|FAIL"; [ ${PIPESTATUS[0]} = 0 ] || echo FAIL
done
if [[ " $P " == *" 0 "* ]]; then
  for b in base head; do rm -rf $O/$b; mkdir -p $O/$b; $D/bin/$d-${b}0 $a; if [ $w = $O ]; then cp $O/*.o $O/$b/; else cp $w/*.o $O/$b/; fi; done
  diff -r $O/base $O/head && echo "objects identical: $(ls $O/head | wc -l)"
  for b in base head; do echo "$d $l $b $(taskset -c 2 perf stat -r $R -x, -e instructions:u $D/bin/$d-${b}0 $a 2>&1 | grep instr)"; done
fi
date +%T; cat /proc/loadavg; rm -rf $O
