#!/bin/bash
# evr.sh ROUNDS CORPUS BASE HEAD [N]: bp/evr.sh on the 9700X, and its table
S=/tmp/claude-0/s/038137940478/scratchpad/step4; cd $S; f=""; for a in $3 $4; do for p in ${PADS:-0 528 1584 2640}; do f="$f pads/$a-$p"; done; done
tar cf - $f bp/evr.sh | zstd -q -3 -T4 | timeout 700 tailscale ssh david@benchpress "cd ~/buster-fast-bench/claude-6460-work && zstd -dq | tar xf - && EXCLUSIVE_OWNER=claude-6460-prof EXCLUSIVE_TITLE='Register allocation: calls have a price' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6460 timeout 600 ~/buster-fast-bench/exclusive.sh timeout -k 5 115 env PADS='${PADS:-0 528 1584 2640}' bash bp/evr.sh $1 $2 $3 $4 2>/dev/null" > bp/evr-$2.txt; python3 -B $S/evdp.py bp/evr-$2.txt ${5:-30}
