#!/bin/sh
# chain5.sh: the final gate. main c968022b1 and the PR's head (final.patch on it), both with the timing patch.
cd "$(dirname "$0")" || exit 1
{
    git -C ../3449-claude-fable/base fetch -q origin main &&
    BASE=c968022b1 ./mk.sh tmain - ticks &&
    BASE=c968022b1 ./mk.sh thead final.patch ticks &&
    EXCLUSIVE_OWNER=claude-fable-3449 EXCLUSIVE_TITLE="3449 inliner splice gate" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 ~/buster-fast-bench/exclusive.sh ./gate.sh g5 5 main head
    echo "exit $?"
} > chain5.log 2>&1
echo done > chain5.status
