#!/bin/bash
cd ~/buster-fast-bench/3445-claude-epic || exit 1
rm -f chain1.status
./mkm.sh m
./mkm.sh v1 v1.patch
[ "$(cat mkm-m.status)" = ok ] && [ "$(cat mkm-v1.status)" = ok ] && ./cells.sh 1 5 v1
echo done > chain1.status
