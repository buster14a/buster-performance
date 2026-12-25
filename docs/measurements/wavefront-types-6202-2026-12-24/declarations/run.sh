#!/bin/bash
# run.sh NAME DRIVER [FLAG]: one unit per case, so that a refusal hides no other
S=/tmp/claude-0/s/828884553907/scratchpad; cd $S/redecl; n=$1; shift; mkdir -p o/$n; N=$(wc -l < n.txt)
export S n; export CMD="$*"
seq 0 $((N-1)) | xargs -P 8 -I{} bash -c 'i={}; o=o/$n/$i; $CMD -w -c c/$i.c -o $o.o 2>$o.err; r=$?; if [ $r -ne 0 ]; then [ $r -gt 128 ] && echo "$i crash" || echo "$i refused"; else clang $o.o b.o -o $o.x 2>/dev/null && { timeout 5 $o.x || echo "$i crash-run"; }; rm -f $o.x; fi' | sort -n > r-$n.txt
wc -l r-$n.txt
