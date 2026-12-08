#!/bin/bash
# chain5.sh: the final tree (c2: the marks, the packed register cache, their tests), built Release and gated against
# main over seven rounds; then its planted faults, each built Develop and run through test-assembler.
cd ~/buster-fast-bench/3452-claude-epic || exit 1
./mk.sh c2 tree-a c2.patch
[ "$(cat mk-c2.status)" = ok ] && ./gate.sh 4 7 c2
git -C tree-b checkout -q -- . && git -C tree-b checkout -q --detach "$(cat base.commit)" && git -C tree-b apply "$PWD/c2.patch" && rm -f faults/status.txt && python3 faults.py tree-b > faults.log 2>&1
echo done > chain5.status
