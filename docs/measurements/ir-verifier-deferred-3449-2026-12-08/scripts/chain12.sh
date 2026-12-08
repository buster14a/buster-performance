#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-3449 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4317 $HOME/buster-fast-bench/exclusive.sh"
rm -f chain12.status
./mkc2.sh commit commit.patch
$L timeout -k 5 300 ./objects.sh o12 base2 commit ocommit
python3 census2_read.py o12/census-*.bin > o12/opcodes.txt 2>&1
for f in o12/census-*.bin; do echo "$f"; python3 census2_read.py $f; done > o12/opcodes-by-input.txt 2>&1
echo done > chain12.status
