#!/bin/bash
# chain6.sh: two placements of the fourth form (the tables out of line; the calls' pass out of line, as main has it),
# each with the gate's timing, and the timing gate of each.
cd ~/buster-fast-bench/3450-claude-epic || exit 1
rm -f chain6.status
./mk.sh ghead5 tree-c v5.patch 1
./mk.sh ghead6 tree-c v6.patch 1
cat mk-ghead5.status mk-ghead6.status
if [ "$(cat mk-ghead5.status)" = ok ]; then ./tgate.sh t4 7 gbase ghead5; fi
if [ "$(cat mk-ghead6.status)" = ok ]; then ./tgate.sh t5 7 gbase ghead6; fi
echo done > chain6.status
