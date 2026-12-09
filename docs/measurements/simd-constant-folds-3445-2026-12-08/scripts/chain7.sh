#!/bin/bash
# chain7.sh: the padded builds, then the four-way whole compiles.
cd ~/buster-fast-bench/3445-claude-epic || exit 1
./mkp.sh basepad pad.patch && ./mkp.sh v6pad v6pad.patch && ./mkp.sh v6 v6.patch && cmp compiler-p-v6 place-2/head/compiler-0 && ./whole4.sh 2 6
echo "chain7 $?" > chain7.status
