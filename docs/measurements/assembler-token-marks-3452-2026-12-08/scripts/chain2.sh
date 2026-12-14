#!/bin/bash
# chain2.sh: the register cache alone (a1) and with the token marks (b1), built and gated against main.
cd ~/buster-fast-bench/3452-claude-epic || exit 1
./mk.sh a1 tree-a a1.patch
./mk.sh b1 tree-b b1.patch
[ "$(cat mk-a1.status)" = ok ] && [ "$(cat mk-b1.status)" = ok ] && ./gate.sh 1 1 a1 b1
echo done > chain2.status
