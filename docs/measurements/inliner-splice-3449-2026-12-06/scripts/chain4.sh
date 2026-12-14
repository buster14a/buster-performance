#!/bin/sh
# chain4.sh: build the i4 ticks compiler, then gate base against i3 and i4 under the lock.
cd "$(dirname "$0")" || exit 1
{
    ./mk.sh ti4 i4.patch ticks &&
    EXCLUSIVE_OWNER=claude-fable-3449 EXCLUSIVE_TITLE="3449 inliner splice gate" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 ~/buster-fast-bench/exclusive.sh ./gate.sh g4 5 base i3 i4
    echo "exit $?"
} > chain4.log 2>&1
echo done > chain4.status
