#!/bin/bash
# chain4.sh: the change as it is proposed (final.patch: head2.patch with its comments brought up to date and one
# local renamed), and its gate against main.
cd ~/buster-fast-bench/3454-unwind-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE=unwind-writer EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
L=$HOME/buster-fast-bench/exclusive.sh
rm -f chain4.status
until [ -f chain3.status ]; do sleep 10; done
./mk.sh final final.patch; [ "$(cat mk-final.status)" = ok ] || { echo "failure final" > chain4.status; exit 1; }
$L ./gate.sh g3 5 main final
echo done > chain4.status
