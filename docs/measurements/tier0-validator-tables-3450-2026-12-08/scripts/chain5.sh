#!/bin/bash
# chain5.sh: the fourth form's two builds (plain and with the gate's timing), then both gates.
cd ~/buster-fast-bench/3450-claude-epic || exit 1
rm -f chain5.status
./mk.sh head4 tree-c v4.patch 0
./mk.sh ghead4 tree-c v4.patch 1
cat mk-head4.status mk-ghead4.status
if [ "$(cat mk-ghead4.status)" = ok ]; then ./tgate.sh t3 9 gbase ghead4; fi
if [ "$(cat mk-head4.status)" = ok ]; then ./bgate.sh b2 7 base head4; fi
echo done > chain5.status
