#!/bin/bash
# The discards benchmark with the link's tables apart from the runtime's within a page: bb5 (bb4 with it), bh8 (bh6
# with it), bh8's test, and gate gb5 of the four.
cd ~/buster-fast-bench/3453-claude-epic
rm -f chainb6.status
export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
M=a6babab21df2f3f190c7e9f119bebfdeaa607996
./mkb.sh bb5 $M bb5.patch
./mkb.sh bh8 $M bh8.patch
if [ "$(cat mkb-bb5.status)" = ok ] && [ "$(cat mkb-bh8.status)" = ok ]; then
    (cd tree-bh8 && ~/buster-fast-bench/exclusive.sh timeout -k 5 300 ../compiler-bh8 test-bind --cross-check) > bind/test-bh8.log 2>&1; echo "test-bind $?" > bind/test-bh8.status
    ./gateb.sh gb5 2 bb5 bh8 bb4 bh6 > gateb-gb5.log 2>&1
fi
echo done > chainb6.status
