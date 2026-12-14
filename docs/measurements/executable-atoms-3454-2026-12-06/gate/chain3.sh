#!/bin/bash
cd ~/buster-fast-bench/3454-atoms-claude-fable || exit 1
rm -f chain3.status
./mk.sh head4 head4.patch; [ "$(cat mk-head4.status)" = ok ] || { echo "failure head4" > chain3.status; exit 1; }
./gate.sh g3 7 1 2 main head3 head4
echo done > chain3.status
