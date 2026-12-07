#!/bin/bash
# Runs each line of QUEUE as a command under the 9700X lock, one hold per line, with a pause between holds.
# usage: queue.sh QUEUE TITLE
D=$HOME/buster-fast-bench/4273-opencode
export EXCLUSIVE_OWNER=4273-opencode
export EXCLUSIVE_TITLE="buster#4273 linker kernel time: $2"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273
cd $D
while IFS= read -r line; do
    [ -z "$line" ] && continue
    echo "== $(date -Is) $line"
    ~/buster-fast-bench/exclusive.sh timeout -k 10 300 bash -c "$line"
    echo "== exit $? $(date -Is)"
    sleep 5
done < "$1"
echo finished
