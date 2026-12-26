#!/bin/bash
# Compile speed: the same program in Jolt and in C, 1, 10 and 100 copies of it, and a hello world to a program.
. "$(dirname "$0")/common.sh"
out=raw/a.tsv; : > $out; state start > raw/a.host
{ uname -r; perf --version; "$CC" --version | head -1; gcc --version | head -1; cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor; cat /sys/devices/system/cpu/cpu10/online 2>/dev/null; sha256sum bin/* in/*; } >> raw/a.host
cp in/* $T/
B=$PWD/bin; cd $T
run() { for ev in $1; do shift; one "$@"; done; }
for r in $(seq 1 ${R:-12}); do
  for ev in $E1 $E2; do
    one jolt.x1 $ev $B/jolt build x1.jt -o j1
    one wf0.x1 $ev $B/buster-wf-cc -c x1.c -o w1.o
    one wf2.x1 $ev $B/buster-wf-opt --wf-opt -O2 -c x1.c -o w1o.o
    one jolt.x10 $ev $B/jolt build x10.jt -o j10
    one wf0.x10 $ev $B/buster-wf-cc -c x10.c -o w10.o
    one jolt.hello $ev $B/jolt build hello.jt -o jh
    one wf0.hello $ev $B/buster-wf-cc -c hello.c -o wh.o
    one ld.hello $ev $B/buster-ld -o wh -dynamic-linker /lib64/ld-linux-x86-64.so.2 /usr/lib/crt1.o /usr/lib/crti.o wh.o -lc /usr/lib/crtn.o -L/usr/lib
    one tcc.x1 $ev $B/tcc -c x1.c -o t1.o
  done
done >> $OLDPWD/$out
for r in 1 2 3 4 5; do
  one jolt.x100 $E1 $B/jolt build x100.jt -o j100
  one wf0.x100 $E1 $B/buster-wf-cc -c x100.c -o w100.o
  one clang0.x1 $E1 "$CC" -w -O0 -c x1.c -o c0.o
  one clang2.x1 $E1 "$CC" -w -O2 -fwrapv -fno-strict-aliasing -c x1.c -o c2.o
  one gcc0.x1 $E1 gcc -w -O0 -c x1.c -o g0.o
done >> $OLDPWD/$out
./wh
cd - >/dev/null; state end >> raw/a.host
