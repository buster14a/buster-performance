#!/bin/bash
# chain7.sh: the final form's two builds (plain and with the gate's timing), then both gates.
cd ~/buster-fast-bench/3450-claude-epic || exit 1
rm -f chain7.status
./mk.sh head7 tree-c v7.patch 0
./mk.sh ghead7 tree-c v7.patch 1
cat mk-head7.status mk-ghead7.status
if [ "$(cat mk-ghead7.status)" = ok ]; then ./tgate.sh t6 11 gbase ghead7; fi
if [ "$(cat mk-head7.status)" = ok ]; then ./bgate.sh b3 7 base head7; fi
echo done > chain7.status
