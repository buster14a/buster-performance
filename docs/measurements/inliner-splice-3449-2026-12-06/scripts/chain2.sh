#!/bin/sh
# chain2.sh: build the i2 ticks compiler, then gate base against i1 and i2 under the lock.
cd "$(dirname "$0")" || exit 1
{
    ./mk.sh ti2 i2.patch ticks &&
    EXCLUSIVE_OWNER=claude-fable-3449 EXCLUSIVE_TITLE="3449 inliner splice gate" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 ~/buster-fast-bench/exclusive.sh ./gate.sh g2 5 base i1 i2
    echo "exit $?"
} > chain2.log 2>&1
echo done > chain2.status
