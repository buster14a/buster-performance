#!/bin/bash
# ps7.sh JOB ROUNDS "CORPORA" NAME...: sends pads/NAME-* and lets the 9700X wait by itself; the result comes back with ps7get.sh JOB
S=/tmp/claude-0/s/038137940478/scratchpad/step4; cd $S; j=$1; r=$2; c=$3; shift 3; f=""; for a in "$@"; do for p in ${PADS:-0 528 1584 2640}; do f="$f pads/$a-$p"; done; done; echo "$*" > bp/$j.names
cat > bp/$j.sh <<G
cd ~/buster-fast-bench/claude-6460-work; rm -f $j.txt $j.done
EXCLUSIVE_OWNER=claude-6460-prof EXCLUSIVE_TITLE='Register allocation: calls have a price' EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6485 ~/buster-fast-bench/exclusive.sh timeout -k 5 115 env PADS='${PADS:-0 528 1584 2640}' bash bp/ps5.sh $r '$c' $* > $j.txt 2> $j.err; echo "\$?" > $j.done
G
tar cf - $f bp/ps5.sh bp/$j.sh | zstd -q -6 -T4 | timeout 580 tailscale ssh david@benchpress "cd ~/buster-fast-bench/claude-6460-work && zstd -dq | tar xf - && for x in $f; do test -x \$x || echo missing \$x; done; setsid nohup bash bp/$j.sh > /dev/null 2>&1 < /dev/null & sleep 3; pgrep -af 'bp/ps5.sh $r' | grep -v pgrep | cut -c1-200 | head -3" 2>/dev/null
