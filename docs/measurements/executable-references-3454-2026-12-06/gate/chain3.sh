#!/bin/bash
cd ~/buster-fast-bench/3454-reference-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE='executable references' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
L=$HOME/buster-fast-bench/exclusive.sh
rm -f chain3.status
./mk.sh head3 head3.patch; [ "$(cat mk-head3.status)" = ok ] || { echo "failure head3" > chain3.status; exit 1; }
$L ./gate.sh g3 7 main head3
echo done > chain3.status
