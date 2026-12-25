#!/bin/bash
# fzall.sh FIRST LAST N: generators 2 to 5 with four ways to compile the copies
S=/tmp/claude-0/s/784911910304/scratchpad
for s in $(seq $1 $2); do for g in 2 3 4 5; do for h in O0 O1 cc opt; do echo "fz$g $s $3 $h"; done; done; done | xargs -P 4 -L 1 nice -n 10 $S/t/mixed.sh
