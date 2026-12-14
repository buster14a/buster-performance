#!/bin/bash
cd ~/buster-fast-bench/3454-reference-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE='executable references' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
L=$HOME/buster-fast-bench/exclusive.sh
rm -f chain1.status
git -C ../3449-claude-fable/base fetch -q origin main || { echo "failure fetch" > chain1.status; exit 1; }
./mk.sh main; [ "$(cat mk-main.status)" = ok ] || { echo "failure main" > chain1.status; exit 1; }
./mk.sh head head.patch; [ "$(cat mk-head.status)" = ok ] || { echo "failure head" > chain1.status; exit 1; }
$L ./gate.sh g1 5 main head
echo done > chain1.status
