#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-4317 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4317 $HOME/buster-fast-bench/exclusive.sh"
rm -f chain22.status
git -C base fetch -q origin +claude/epic-cannon-nnaf6f:refs/heads/final-base && for t in tree-p tree-t; do git -C $t fetch -q origin final-base; git -C $t cat-file -t 9385854832708c313fa50bb8f20e98f15e033390 || exit 1; done
true
echo 9385854832708c313fa50bb8f20e98f15e033390 > base.commit
./mk.sh b1 b1.patch
./mk.sh f1 f1.patch
cp base-3a7ab4d4.commit base.commit
./tests.sh f1
$L timeout -k 5 420 ./gate.sh g16 9 b1 f1
python3 gate_table.py g16 b1 f1 > g16.md 2> g16.err
$L env KINDS=abi timeout -k 5 420 ./rows.sh w11 15 b1 f1
python3 rows_table.py w11/rows.txt b1 f1 > w11.md 2> w11.err
$L env KINDS=abi SIZES="32 64 128" timeout -k 5 420 ./rows.sh w12 30 b1 f1
python3 rows_table.py w12/rows.txt b1 f1 > w12.md 2> w12.err
$L timeout -k 5 500 ./rows.sh w13 5 b1 f1
python3 rows_table.py w13/rows.txt b1 f1 > w13.md 2> w13.err
echo done > chain22.status
