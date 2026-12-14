#!/bin/sh
# chain2.sh: build head2 (the per-call loop split by whether the function has asm bodies), then gate main against it.
cd "$(dirname "$0")" || exit 1
{
    ./mk.sh head2 head2.patch &&
    EXCLUSIVE_OWNER=claude-fable-3450 EXCLUSIVE_TITLE="3450 typed-stream validator gate" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3450 ~/buster-fast-bench/exclusive.sh ./gate.sh g2 5 main head2
    echo "exit $?"
} > chain2.log 2>&1
echo done > chain2.status
