#!/bin/bash
# every tile target gives the default object, over the fuzzer's programs
S=/tmp/claude-0/s/004906390430/scratchpad
one(){ f=$1; b=$(basename $f .c); t=$(mktemp -d); if $S/h12/buster-wf-cc -c -w $f -o $t/d.o 2>$t/d.txt; then r=ok; else r=no; fi
 for n in 16 17 19 23 31 32 33 47 63 64 65 80; do if $S/h12/buster-wf-cc --tile-target $n -c -w $f -o $t/t.o 2>$t/t.txt; then q=ok; else q=no; fi; if [ $q != $r ] || { [ $r = ok ] && ! cmp -s $t/d.o $t/t.o; }; then echo "DIFF $b target $n $r $q"; fi; rm -f $t/t.o; done; rm -r $t; echo "done $r"; }
export -f one; export S; ls $S/hf4/*.c | xargs -P 4 -I{} bash -c 'one {}' | sort | uniq -c | sort -rn | head -12
