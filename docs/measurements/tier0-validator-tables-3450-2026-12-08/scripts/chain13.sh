#!/bin/bash
# chain13.sh: the final gate with fresh copies every round (tgate2.sh, bgate2.sh): the head (v12.patch on main with
# #4525: the tables' functions named in the start order) against the base, and the base against itself (a second name
# for the same file), 15 rounds each; then the benchmarks' gate, 9 rounds.
cd ~/buster-fast-bench/3450-claude-epic || exit 1
rm -f chain13.status
./mk3.sh ghead12 tree-c v12.patch 1 0 0
./mk3.sh head12 tree-c v12.patch 0 0 0
cp compiler-gbase9 compiler-gbase9twin
cat mk-ghead12.status mk-head12.status
if [ "$(cat mk-ghead12.status)" = ok ]; then
    ./tgate2.sh t20 15 gbase9 ghead12
    python3 tgate_table.py t20 gbase9 ghead12 > t20.md; python3 rest_table.py t20 gbase9 ghead12 > t20-rest.md
fi
./tgate2.sh t21 15 gbase9 gbase9twin
python3 tgate_table.py t21 gbase9 gbase9twin > t21.md; python3 rest_table.py t21 gbase9 gbase9twin > t21-rest.md
if [ "$(cat mk-head12.status)" = ok ]; then ./bgate2.sh b5 9 base9 head12; fi
echo done > chain13.status
