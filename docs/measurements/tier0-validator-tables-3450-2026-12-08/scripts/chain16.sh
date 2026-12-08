#!/bin/bash
# chain16.sh PATCH NAME: the gated build's code against the build of PATCH (the pull request's last diff, which differs
# from the gated v12.patch in tests, comments and documents): both with the gate's timing; the start order's section
# (.text.buster_start), which holds the vector path and its tables, must be the same bytes.
cd ~/buster-fast-bench/3450-claude-epic || exit 1
patch=$1; name=$2
rm -f chain16.status
./mk3.sh $name tree-c $patch 1 0 0
{
    cat mk-$name.status
    for c in ghead12 $name; do
        objcopy -O binary --only-section=.text.buster_start compiler-$c /dev/shm/claude-epic-3450-$c.start
        sha256sum /dev/shm/claude-epic-3450-$c.start | sed "s| .*/claude-epic-3450-| |"
        wc -c < /dev/shm/claude-epic-3450-$c.start
    done
    cmp /dev/shm/claude-epic-3450-ghead12.start /dev/shm/claude-epic-3450-$name.start && echo "the start sections are the same bytes"
    diff compiler-ghead12.nm compiler-$name.nm > /dev/null && echo "the validator's functions are at the same addresses"
    rm -f /dev/shm/claude-epic-3450-*.start
} > start-compare-$name.txt 2>&1
echo done > chain16.status
