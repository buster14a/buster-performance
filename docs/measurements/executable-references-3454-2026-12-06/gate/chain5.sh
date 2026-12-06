#!/bin/bash
cd ~/buster-fast-bench/3454-reference-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE='executable references' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
L=$HOME/buster-fast-bench/exclusive.sh
rm -f chain5.status
./mk.sh head5 head5.patch; [ "$(cat mk-head5.status)" = ok ] || { echo "failure head5" > chain5.status; exit 1; }
$L ./gate.sh g5 7 main head3 head5
for v in main head3 head5; do echo "$v $(objdump -d --disassemble=executable_resolve compiler-$v | grep -c 1to16)"; done > g5/broadcasts.txt
echo done > chain5.status
