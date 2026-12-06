#!/bin/sh
# chain3.sh: build the i3 ticks compiler, then gate base against i2 and i3 under the lock.
cd "$(dirname "$0")" || exit 1
{
    ./mk.sh ti3 i3.patch ticks &&
    EXCLUSIVE_OWNER=claude-fable-3449 EXCLUSIVE_TITLE="3449 inliner splice gate" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 ~/buster-fast-bench/exclusive.sh ./gate.sh g3 5 base i2 i3
    echo "exit $?"
} > chain3.log 2>&1
echo done > chain3.status
