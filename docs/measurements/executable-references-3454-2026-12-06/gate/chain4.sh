#!/bin/bash
cd ~/buster-fast-bench/3454-reference-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE='executable references' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
L=$HOME/buster-fast-bench/exclusive.sh
rm -f chain4.status
./mk.sh head4 head4.patch; [ "$(cat mk-head4.status)" = ok ] || { echo "failure head4" > chain4.status; exit 1; }
$L ./gate.sh g4 7 main head3 head4
for v in main head3 head4; do echo "$v $(objdump -d --disassemble=executable_resolve compiler-$v | grep -c 1to16)"; done > g4/broadcasts.txt
echo done > chain4.status
