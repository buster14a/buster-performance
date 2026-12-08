#!/bin/bash
# chain4.sh: the marks with the packed register cache (c1), built, then five rounds against main and the marks alone.
cd ~/buster-fast-bench/3452-claude-epic || exit 1
./mk.sh c1 tree-b c1.patch
[ "$(cat mk-c1.status)" = ok ] && ./gate.sh 3 5 m1 c1
echo done > chain4.status
