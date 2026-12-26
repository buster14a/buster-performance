#!/bin/bash
# -O0 code with exact frames against today's 256 bytes and more; and one program from source to an executable.
. "$(dirname "$0")/common.sh"
out=raw/g.tsv; : > $out; state start > raw/g.host; sha256sum g/run/* g/buster* >> raw/g.host; cp in/* $T/
E=cycles:u,instructions:u,branch-misses:u,ls_dispatch.ld_dispatch:u,ls_dispatch.store_dispatch:u
for r in 1 2 3 4 5 6 7; do for p in 0 1040 2096 4176; do for b in wf0 fr; do
  d=e; [ $b = fr ] && d=g
  one speed.$b.$p $E $d/run/speed.$b.$p --size 10 --memdb --testset main
  one jolt.$b.$p $E $d/run/jolt.$b.$p build $T/x10.jt -o $T/q
  for s in arithmetic calls closures strings tables; do one lua-$s.$b.$p $E $d/run/lua.$b.$p e/lua/$s.lua; done
done; done; done >> $out
B=$PWD/bin; O=$PWD/raw; X=$PWD/darwin.o; F=$PWD/g/buster-wf-cc.fix; cd $T
taskset -c 2 $B/spawn 101 -- $B/jolt build x1.jt -o j1 -- $B/buster-wf-cc -c x1.c -o w1.o -- $B/buster-ld -o wx1 -dynamic-linker /lib64/ld-linux-x86-64.so.2 /usr/lib/crt1.o /usr/lib/crti.o w1.o $X -lc /usr/lib/crtn.o -L/usr/lib \
  -- $B/buster-wf-cc -c hello.c -o wh.o -- $F -c hello.c -o wh.o -- $B/buster-wf-cc -c hello.c -o wh.o -- $F -c hello.c -o wh.o > $O/g.wall
./wx1 build hello.jt -o jh2 && cmp jh jh2 && echo "same output" >> $O/g.wall
cd - >/dev/null; state end >> raw/g.host
