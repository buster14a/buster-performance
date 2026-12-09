#!/bin/bash
# chain6.sh: once the whole compiles' rounds are done: the placements, then the final head's pipeline bins.
cd ~/buster-fast-bench/3445-claude-epic || exit 1
rm -f chain6.status
until [ -f whole-2.status ]; do sleep 20; done
./place.sh 1 3
./mkt.sh v6 v6.patch && ./pipeline.sh 4 3 v6
echo done > chain6.status
