#!/bin/bash
# queue.sh PLAN: one hold for each line, whose commands are separated by +
cd "$(dirname "$0")"; export EXCLUSIVE_OWNER=claude-5689 EXCLUSIVE_TITLE="#5689: what constant parameters are worth" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5689
while read -r line; do
    [ -e STOP ] && break
    t=$(date +%s); ~/buster-fast-bench/exclusive.sh timeout 125 bash -c 's=$(date +%s); while read -r -d + spec; do eval "$spec" || exit 1; done <<< "$1+"; echo "held $(($(date +%s) - s)) s"' _ "$line" < /dev/null >> queue.err 2>&1; s=$?
    echo "$line exit $s after $(($(date +%s) - t)) s with the wait, $(date -u +%T), $(tail -1 queue.err)" >> queue.log; sleep 3
done < "$1"
echo "queue $1 done" >> queue.log
