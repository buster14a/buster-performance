#!/bin/bash
# Run time of -O0 code with locals ranked jolt's way against the order of declaration, at four placements.
. "$(dirname "$0")/common.sh"
out=raw/e.tsv; : > $out; state start > raw/e.host; sha256sum e/run/* >> raw/e.host; cp in/x10.jt $T/
E=cycles:u,instructions:u,branch-misses:u,ls_dispatch.ld_dispatch:u,ls_dispatch.store_dispatch:u
perf stat -e $E true >/dev/null 2>&1 || E=cycles:u,instructions:u,branch-misses:u
builds="wf0.0 wf0r.0 wf0.1040 wf0r.1040 wf0.2096 wf0r.2096 wf0.4176 wf0r.4176 clang0.0 clang2.0 wf2.0"
for r in $(seq 1 ${R:-6}); do
  for b in $builds; do
    one speed.$b $E e/run/speed.$b --size 10 --memdb --testset main
    one jolt.$b $E e/run/jolt.$b build $T/x10.jt -o $T/q
    for s in arithmetic calls closures strings tables; do one lua-$s.$b $E e/run/lua.$b e/lua/$s.lua; done
  done
done >> $out
state end >> raw/e.host
