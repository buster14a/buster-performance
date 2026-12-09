#!/bin/bash
# chain3.sh: the scalar floating fold's census; then the cells (with the scalar ones) for three forms of the scalar
# entry: v2 (a word stored into a zeroed value), v3 (whole values stored), v4 (operands in registers).
cd ~/buster-fast-bench/3445-claude-epic || exit 1
rm -f chain3.status
./census2.sh "$(cat base.commit)"
./mkm.sh m && ./mkm.sh v2 v2.patch && ./mkm.sh v3 v3.patch && ./mkm.sh v4 v4.patch && ./cells.sh 2 5 v2 v3 v4
echo done > chain3.status
