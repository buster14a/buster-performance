#!/bin/bash
# After the import confirmation gate: bh7 (bh6 with the names after the symbols), its test, and gate gb3.
cd ~/buster-fast-bench/3453-claude-epic
rm -f chainb4.status
until [ -f chain10.status ]; do sleep 20; done
export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
M=a6babab21df2f3f190c7e9f119bebfdeaa607996
./mkb.sh bh7 $M bh7.patch
(cd tree-bh7 && ~/buster-fast-bench/exclusive.sh timeout -k 5 300 ../compiler-bh7 test-bind --cross-check) > bind/test-bh7.log 2>&1; echo "test-bind $?" > bind/test-bh7.status
./gateb.sh gb3 2 bb4 bh6 bh7 > gateb-gb3.log 2>&1
echo done > chainb4.status
