#!/bin/bash
# ctest.sh DRIVER: c-testsuite's programs with this driver at -O2, checked by the verifiers and run; WF_PROTO selects the steps
S=/tmp/claude-0/s/038137940478/scratchpad; w=$(mktemp -d); n=0; bad=0
one() { f=$1; b=$(basename $f .c); $2 -O2 --opt-verify -w -c $f -o $3/$b.o > $3/$b.msg 2>&1 || { echo "$b compile: $(head -1 $3/$b.msg | cut -c1-200)"; return; }; clang -no-pie $3/$b.o -o $3/$b -lm 2>/dev/null || { echo "$b link"; return; }; (cd $3 && timeout 10 ./$b > $b.out 2>&1); s=$?; cmp -s $3/$b.out $f.expected && [ $s = 0 ] || echo "$b run: exit $s"; }
export -f one; ls $S/wf-inputs/c-testsuite/tests/single-exec/*.c | xargs -P 4 -I{} bash -c 'one {} '$1' '$w | sort | head -${3:-12}; ls $w/*.out | wc -l; rm -rf $w
