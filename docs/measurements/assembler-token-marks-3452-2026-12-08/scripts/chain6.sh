#!/bin/bash
# chain6.sh COMMIT: the pull request's change (final.patch) on the newer main COMMIT: both built Release and gated over
# five rounds; then the planted faults again, each built Develop and run through the final test-assembler.
cd ~/buster-fast-bench/3452-claude-epic || exit 1
rm -f chain6.status
git -C base fetch -q origin main || exit 1
[ -f compiler-am-251d76b91 ] || cp compiler-am compiler-am-251d76b91
echo "$1" > base.commit
./mk.sh am tree-a
./mk.sh c3 tree-a final.patch
[ "$(cat mk-am.status)" = ok ] && [ "$(cat mk-c3.status)" = ok ] && ./gate.sh 5 5 c3
git -C tree-b checkout -q -- . && git -C tree-b checkout -q --detach "$1" && git -C tree-b apply "$PWD/final.patch" && FAULTS_DIR=faults-final python3 faults2.py tree-b > faults-final.log 2>&1
echo done > chain6.status
