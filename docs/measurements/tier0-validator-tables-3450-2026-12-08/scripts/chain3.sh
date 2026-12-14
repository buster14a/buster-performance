#!/bin/bash
# chain3.sh: the four builds (base and head, each plain and with the gate's timing), then a pilot of both gates.
cd ~/buster-fast-bench/3450-claude-epic || exit 1
rm -f chain3.status
./mk.sh base tree-p - 0
./mk.sh head tree-p v1.patch 0
./mk.sh gbase tree-c - 1
./mk.sh ghead tree-c v1.patch 1
cat mk-base.status mk-head.status mk-gbase.status mk-ghead.status
if [ "$(cat mk-gbase.status)" = ok ] && [ "$(cat mk-ghead.status)" = ok ]; then ./tgate.sh t1 3 gbase ghead; fi
if [ "$(cat mk-base.status)" = ok ] && [ "$(cat mk-head.status)" = ok ]; then ./bgate.sh b1 3 base head; fi
echo done > chain3.status
