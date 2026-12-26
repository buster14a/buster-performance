#!/bin/bash
# Speed of the generated code: jolt's compiler as built by each compiler, on 10 copies of itself, and jolt's own benchmark.
. "$(dirname "$0")/common.sh"
out=raw/c.tsv; : > $out; state start > raw/c.host; sha256sum run/* >> raw/c.host; cp in/x10.jt $T/
for r in $(seq 1 ${R:-12}); do
  for b in clang0 clang1 clang2 gcc0 gcc2 wf0 wf0r wf1 wf2; do
    one jolt.$b $E1 run/jolt.$b build $T/x10.jt -o $T/q
    [ $r -gt 5 ] || [ ! -x run/compute.$b ] || one compute.$b $E1 run/compute.$b 40
  done
done >> $out
state end >> raw/c.host
