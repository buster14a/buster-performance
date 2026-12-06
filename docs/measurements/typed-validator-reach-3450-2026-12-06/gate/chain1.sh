#!/bin/sh
# chain1.sh: build main and head, then gate them under the lock.
cd "$(dirname "$0")" || exit 1
{
    ./mk.sh main - && ./mk.sh head head.patch &&
    EXCLUSIVE_OWNER=claude-fable-3450 EXCLUSIVE_TITLE="3450 typed-stream validator gate" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3450 ~/buster-fast-bench/exclusive.sh ./gate.sh g1 5 main head
    echo "exit $?"
} > chain1.log 2>&1
echo done > chain1.status
