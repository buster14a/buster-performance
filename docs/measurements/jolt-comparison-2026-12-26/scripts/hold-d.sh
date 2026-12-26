#!/bin/bash
# Wall time of hold-a's commands, and its second half again: 100 copies, clang and gcc.
. "$(dirname "$0")/common.sh"
state start > raw/d.host; cp in/* $T/; B=$PWD/bin; O=$PWD/raw; cd $T
GCC=$(command -v gcc)
LD="$B/buster-ld -o wh -dynamic-linker /lib64/ld-linux-x86-64.so.2 /usr/lib/crt1.o /usr/lib/crti.o wh.o -lc /usr/lib/crtn.o -L/usr/lib"
taskset -c 2 $B/spawn 101 -- $B/jolt build x1.jt -o j1 -- $B/buster-wf-cc -c x1.c -o w1.o -- $B/buster-wf-opt --wf-opt -O2 -c x1.c -o w1o.o -- $B/tcc -c x1.c -o t1.o \
  -- $B/jolt build hello.jt -o jh -- $B/buster-wf-cc -c hello.c -o wh.o -- $LD > $O/d.wall
taskset -c 2 $B/spawn 41 -- $B/jolt build x10.jt -o j10 -- $B/buster-wf-cc -c x10.c -o w10.o >> $O/d.wall
taskset -c 2 $B/spawn 15 -- $B/jolt build x100.jt -o j100 -- $B/buster-wf-cc -c x100.c -o w100.o -- "$CC" -w -O0 -c x1.c -o c0.o -- $GCC -std=gnu17 -w -O0 -c x1.c -o g0.o >> $O/d.wall
taskset -c 2 $B/spawn 5 -- "$CC" -w -O2 -c x1.c -o c2.o -- $GCC -std=gnu17 -w -O2 -c x1.c -o g2.o >> $O/d.wall
for r in 1 2 3 4 5 6 7; do
  one jolt.x100 $E1 $B/jolt build x100.jt -o j100
  one wf0.x100 $E1 $B/buster-wf-cc -c x100.c -o w100.o
  one clang0.x1 $E1 "$CC" -w -O0 -c x1.c -o c0.o
  one gcc0.x1 $E1 $GCC -std=gnu17 -w -O0 -c x1.c -o g0.o
done > $O/d.tsv
./wh
cd - >/dev/null; state end >> raw/d.host
