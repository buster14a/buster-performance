#!/bin/bash
# m1 again after its first script was stopped (it fetched main by a short id, which GitHub refuses): waits for the
# tree of main before homes that the first one is building, then the rest of m1.
cd ~/buster-fast-bench/3743-claude-homes-cost
while pgrep -f "[t]ree.sh pre" > /dev/null; do sleep 10; done
exec ./m1.sh
