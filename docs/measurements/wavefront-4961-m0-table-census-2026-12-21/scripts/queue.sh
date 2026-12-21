#!/usr/bin/env bash
# queue.sh: the census's IBS sessions, each its own lock hold.
cd ~/buster-fast-bench/m0-census-claude
for i in 1 2 3; do ./lock.sh ./ibs_loop.sh sqlite 2000 300007 ibs$i || echo "sqlite $i failed"; done
for i in 1 2 3; do ./lock.sh ./ibs_loop.sh raddbg 400 300007 ibs$i || echo "raddbg $i failed"; done
echo "queue done"
