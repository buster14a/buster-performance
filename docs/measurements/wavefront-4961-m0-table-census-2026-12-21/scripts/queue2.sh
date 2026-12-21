#!/usr/bin/env bash
# queue2.sh: raddbg again at a period that the sampling limit (63,300 a second) does not throttle.
cd ~/buster-fast-bench/m0-census-claude
for i in 1 2 3; do ./lock.sh ./ibs_loop.sh raddbg 600 600011 ibsB$i || echo "raddbg B$i failed"; done
echo "queue done"
