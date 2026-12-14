#!/bin/bash
# chain4.sh: the committed head (v5.patch): the cells, the whole compiles, the pipeline bins.
cd ~/buster-fast-bench/3445-claude-epic || exit 1
rm -f chain4.status
./mkm.sh v5 v5.patch && ./cells.sh 3 5 v5
./mkp.sh base && ./mkp.sh v5 v5.patch && ./whole.sh 1 6 v5
./mkt.sh v5 v5.patch && ./pipeline.sh 3 6 v5
echo done > chain4.status
