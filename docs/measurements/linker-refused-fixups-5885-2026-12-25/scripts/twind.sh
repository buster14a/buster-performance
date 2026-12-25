#!/bin/bash
# twind.sh SEED OUT, on the default lanes: does the build that runs twice in a round look faster? main,head,main / main,head,head / main,head,main,head
set -eu
here=$HOME/buster-fast-bench; me=$here/claude-5885-hpc; new=$here/claude-5885-linker-d243f0d1b117408e
cd $here/linker-inputs/f5cf1c344517031c
i=0
for arms in "base head base" "base head head" "base head base head"; do
    b=(); for a in $arms; do for p in 0 1 2 3; do b+=($new/$a/p$p/buster-ld); done; done
    $me/twind hello_pie.line 18 $(($1 * 10 + i)) "${b[@]}" > $me/$2.$i.txt; i=$((i + 1))
done
