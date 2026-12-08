#!/bin/bash
# chain4.sh: the third form's two builds (plain and with the gate's timing), then a pilot of the timing gate.
cd ~/buster-fast-bench/3450-claude-epic || exit 1
rm -f chain4.status
./mk.sh head3 tree-c v3.patch 0
./mk.sh ghead3 tree-c v3.patch 1
cat mk-head3.status mk-ghead3.status
if [ "$(cat mk-ghead3.status)" = ok ]; then ./tgate.sh t2 5 gbase ghead3; fi
echo done > chain4.status
