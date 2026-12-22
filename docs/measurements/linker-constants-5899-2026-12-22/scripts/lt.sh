#!/bin/bash
# lt.sh BINARY: the phases of the merge, one lane and default lanes
cd ~/buster-fast-bench/5899-claude; mkdir -p /dev/shm/5899-claude
for l in "--lanes=1" ""; do for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15; do taskset -c $([ -n "$l" ] && echo 2 || echo 0-15) ./$1 $l --merge-strings $(cat lines/line-buster_self) -o /dev/shm/5899-claude/lt 2>&1 | grep "^LT" | sed "s/^LT/LT[$l]/"; done; done
rm /dev/shm/5899-claude/lt
