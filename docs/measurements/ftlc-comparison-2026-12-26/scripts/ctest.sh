#!/bin/bash
# c-testsuite single-exec: each compiler configuration, output and exit status against .expected.
# Usage: ctest.sh DIR OUT
S=/tmp/claude-0/s/848372609276/scratchpad; B=$S/buster-build; T=$1; O=$2; mkdir -p $O
run() { # config test
  cfg=$1 t=$2 b=$(basename $t .c); d=$O/$cfg; mkdir -p $d; x=$d/$b
  case $cfg in
    ftlc-O0) timeout 60 $S/bin/ftlc -O0 -w $t -o $x >$x.log 2>&1;;
    ftlc-O3) timeout 60 $S/bin/ftlc -w $t -o $x >$x.log 2>&1;;
    ftlc-O3-c17) timeout 60 $S/bin/ftlc -std=c17 -w $t -o $x >$x.log 2>&1;;
    buster-O0) timeout 60 $B/buster-wf-cc -w -c $t -o $x.o >$x.log 2>&1 && clang -no-pie $x.o -o $x -lm >>$x.log 2>&1;;
    buster-O2) timeout 60 $B/buster-wf-opt --wf-opt -O2 -w -c $t -o $x.o >$x.log 2>&1 && clang -no-pie $x.o -o $x -lm >>$x.log 2>&1;;
    clang-O2) clang -O2 -w $t -o $x -lm >$x.log 2>&1;;
  esac
  rc=$?
  if [ $rc -ne 0 ]; then echo "$cfg $b COMPILE $(head -c 200 $x.log | tr '\n' ' ')"; return; fi
  (cd $T; timeout 10 $x > $x.out 2>&1); r=$?
  if [ $r -ne 0 ] || ! cmp -s $x.out $t.expected; then echo "$cfg $b RUN status=$r"; else echo "$cfg $b ok"; fi
}
export -f run; export S B T O
for cfg in ftlc-O0 ftlc-O3 ftlc-O3-c17 buster-O0 buster-O2 clang-O2; do ls $T/*.c | xargs -P 4 -I{} bash -c "run $cfg {}"; done > $O/results.txt
for cfg in ftlc-O0 ftlc-O3 ftlc-O3-c17 buster-O0 buster-O2 clang-O2; do echo "$cfg ok=$(grep -c "^$cfg .* ok$" $O/results.txt) fail=$(grep "^$cfg " $O/results.txt | grep -vc " ok$")"; done
grep -v " ok$" $O/results.txt | sort
