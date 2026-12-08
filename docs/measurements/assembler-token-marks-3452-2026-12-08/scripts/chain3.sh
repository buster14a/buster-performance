#!/bin/bash
# chain3.sh: the marks with main's register cache (m1), built, then five rounds of every variant against main.
cd ~/buster-fast-bench/3452-claude-epic || exit 1
./mk.sh m1 tree-a m1.patch
[ "$(cat mk-m1.status)" = ok ] && ./gate.sh 2 5 a1 b1 m1
echo done > chain3.status
