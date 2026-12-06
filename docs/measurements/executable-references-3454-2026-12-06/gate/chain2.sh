#!/bin/bash
cd ~/buster-fast-bench/3454-reference-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE='executable references' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
L=$HOME/buster-fast-bench/exclusive.sh
rm -f chain2.status
./mk.sh head2 head2.patch; [ "$(cat mk-head2.status)" = ok ] || { echo "failure head2" > chain2.status; exit 1; }
$L ./gate.sh g2 5 main head2
echo done > chain2.status
