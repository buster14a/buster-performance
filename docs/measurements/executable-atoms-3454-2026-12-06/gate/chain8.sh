#!/bin/bash
# chain8.sh: the change as proposed (head5) under perf on one lane: a static executable of 1 worker (every block
# mixed) and a dynamic PIE of 180,000 (nearly every block a run).
cd ~/buster-fast-bench/3454-atoms-claude-fable || exit 1
rm -f chain8.status
./prof.sh p6 static 1 main head5
./prof.sh p7 dynamic 180000 main head5
echo done > chain8.status
