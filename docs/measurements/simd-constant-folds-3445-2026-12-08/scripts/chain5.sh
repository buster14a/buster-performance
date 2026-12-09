#!/bin/bash
# chain5.sh: the final head (v6.patch): the cells, the whole compiles, the pipeline bins.
cd ~/buster-fast-bench/3445-claude-epic || exit 1
rm -f chain5.status
./mkm.sh v6 v6.patch && ./cells.sh 4 5 v6
./mkp.sh v6 v6.patch && ./whole.sh 2 6 v6
./mkt.sh v6 v6.patch && ./pipeline.sh 4 6 v6
echo done > chain5.status
