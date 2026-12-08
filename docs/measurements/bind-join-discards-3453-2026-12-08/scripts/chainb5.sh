#!/bin/bash
# After the library row's check: bh7 (bh6 with the names after the symbols) built again, its test, and gate gb4.
cd ~/buster-fast-bench/3453-claude-epic
rm -f chainb5.status
until grep -q done chain11.status 2>/dev/null; do sleep 20; done
export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
M=a6babab21df2f3f190c7e9f119bebfdeaa607996
git -C tree-bh7 checkout -q -f . || exit 1
./mkb.sh bh7 $M bh7.patch
if [ "$(cat mkb-bh7.status)" = ok ]; then
    (cd tree-bh7 && ~/buster-fast-bench/exclusive.sh timeout -k 5 300 ../compiler-bh7 test-bind --cross-check) > bind/test-bh7.log 2>&1; echo "test-bind $?" > bind/test-bh7.status
    ./gateb.sh gb4 2 bb4 bh6 bh7 > gateb-gb4.log 2>&1
fi
echo done > chainb5.status
