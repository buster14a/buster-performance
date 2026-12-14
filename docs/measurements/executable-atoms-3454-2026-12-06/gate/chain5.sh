#!/bin/bash
# chain5.sh: head5 (the buckets' file-offset deltas in the layout, not a table each lane fills), on 1 lane and on 4.
cd ~/buster-fast-bench/3454-atoms-claude-fable || exit 1
rm -f chain5.status
./mk.sh head5 head5.patch
if [ "$(cat mk-head5.status)" = ok ]; then
    ./gate.sh g6 7 1 2 main head5
    ./gate.sh g7 7 4 2-5 main head5
fi
echo done > chain5.status
