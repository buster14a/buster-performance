#!/bin/bash
cd ~/buster-fast-bench/3454-atoms-claude-fable || exit 1
rm -f chain2.status
./mk.sh head3 head3.patch; [ "$(cat mk-head3.status)" = ok ] || { echo "failure head3" > chain2.status; exit 1; }
./gate.sh g2 5 1 2 main head3
echo done > chain2.status
