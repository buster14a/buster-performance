#!/bin/bash
# chain11.sh: the head with its out-of-line tables' functions named in the start order (v11.patch), which v10's builds
# had in cold .text: as it is and with 1 and 3 unused functions ahead of the vector path, each against the base's gate
# build.
cd ~/buster-fast-bench/3450-claude-epic || exit 1
rm -f chain11.status
./mk3.sh ghead11 tree-c v11.patch 1 0 0
./mk3.sh ghead11p1 tree-c v11.patch 1 1 0
./mk3.sh ghead11p3 tree-c v11.patch 1 3 0
n=15
for v in ghead11 ghead11p1 ghead11p3; do
    if [ "$(cat mk-$v.status)" = ok ]; then
        ./tgate.sh t$n 5 gbase9 $v
        python3 tgate_table.py t$n gbase9 $v > t$n.md; python3 rest_table.py t$n gbase9 $v > t$n-rest.md
    fi
    n=$((n + 1))
done
echo done > chain11.status
