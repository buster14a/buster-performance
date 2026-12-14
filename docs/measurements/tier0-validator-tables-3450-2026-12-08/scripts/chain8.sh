#!/bin/bash
# chain8.sh: the final gate, on main with #4525 (base9) and the pull request's code on it (head9): the four builds
# (each plain and with the gate's timing), the timing gate and the benchmarks' gate.
cd ~/buster-fast-bench/3450-claude-epic || exit 1
rm -f chain8.status
cp -n base.commit base1.commit
git -C base fetch -q origin main && git -C tree-c cat-file -e 1471b85958a26e878a0da69e0b4a2ea85e3d44ad && echo 1471b85958a26e878a0da69e0b4a2ea85e3d44ad > base.commit || { echo "fetch failed" > chain8.status; exit 1; }
./mk.sh base9 tree-c - 0
./mk.sh head9 tree-c v9.patch 0
./mk.sh gbase9 tree-c - 1
./mk.sh ghead9 tree-c v9.patch 1
cat mk-base9.status mk-head9.status mk-gbase9.status mk-ghead9.status
if [ "$(cat mk-gbase9.status)" = ok ] && [ "$(cat mk-ghead9.status)" = ok ]; then ./tgate.sh t7 11 gbase9 ghead9; fi
if [ "$(cat mk-base9.status)" = ok ] && [ "$(cat mk-head9.status)" = ok ]; then ./bgate.sh b4 7 base9 head9; fi
echo done > chain8.status
