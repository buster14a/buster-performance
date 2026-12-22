#!/bin/bash
# base and head interleaved, output on /dev/shm, one lock hold
cd "$(dirname "$0")"; O=/dev/shm/5850-claude; mkdir -p $O/base $O/head
one() { # arm unit
  if [ $2 = sqlite ]; then a="-c -w sqlite3.c -o $O/$1/s.o"; d=.; else a="-c -w $(cd lua; ls *.c | tr '\n' ' ')"; d=lua; fi
  (cd $d; [ $d = lua ] && b=../cc-$1 || b=./cc-$1; if [ $d = lua ]; then mkdir -p $O/$1/l; cd $O/$1/l; a="-c -w $(ls $OLDPWD/*.c | tr '\n' ' ')"; b=$OLDPWD/../cc-$1; fi
   taskset -c 2 perf stat -x, -o $O/p -e instructions:u,cycles:u,cycles $b $a || echo FAILED $1 $2
   awk -F, -v k="$1 $2" '/^[0-9]/{printf "%s %s %s\n",k,$3,$1}' $O/p)
}
for u in sqlite lua; do for a in base head; do one $a $u >/dev/null; done; for r in $(seq 25); do if [ $((r%2)) = 0 ]; then one base $u; one head $u; else one head $u; one base $u; fi; done; done
cmp $O/base/s.o $O/head/s.o; diff -r $O/base/l $O/head/l && echo objects-identical; rm -rf $O
