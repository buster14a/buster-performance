#!/bin/bash
cd ~/buster-fast-bench/3454-atoms-claude-fable || exit 1
rm -f chain1.status
./mk.sh main; [ "$(cat mk-main.status)" = ok ] || { echo "failure main" > chain1.status; exit 1; }
./mk.sh head head.patch; [ "$(cat mk-head.status)" = ok ] || { echo "failure head" > chain1.status; exit 1; }
./gate.sh g1 5 1 2 main head
echo done > chain1.status
