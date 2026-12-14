#!/bin/bash
# chain10.sh: placement variants of the head (v10.patch on main with #4525), each against the base's gate build: as it
# is, with 1 and with 3 unused functions ahead of the vector path, with the vector path at a multiple of 64 bytes, and
# the base itself so aligned.
cd ~/buster-fast-bench/3450-claude-epic || exit 1
rm -f chain10.status
./mk3.sh ghead10 tree-c v10.patch 1 0 0
./mk3.sh ghead10p1 tree-c v10.patch 1 1 0
./mk3.sh ghead10p3 tree-c v10.patch 1 3 0
./mk3.sh ghead10a tree-c v10.patch 1 0 1
./mk3.sh gbase9a tree-c - 1 0 1
n=10
for v in ghead10 ghead10p1 ghead10p3 ghead10a gbase9a; do
    if [ "$(cat mk-$v.status)" = ok ]; then
        ./tgate.sh t$n 5 gbase9 $v
        python3 tgate_table.py t$n gbase9 $v > t$n.md; python3 rest_table.py t$n gbase9 $v > t$n-rest.md
    fi
    n=$((n + 1))
done
echo done > chain10.status
