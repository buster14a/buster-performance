#!/bin/bash
# queue14.sh PLAN: one hold of the lock for each line of PLAN; its comparisons, separated by `+`, follow each other. A file STOP14 ends it.
cd "$(dirname "$0")" || exit 1
export EXCLUSIVE_OWNER=claude-6086 EXCLUSIVE_TITLE="Structure copies that wait (#6086)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6086
while read -r line; do
    [ -e STOP14 ] && break
    t=$(date +%s); ~/buster-fast-bench/exclusive.sh timeout 125 bash -c 's=$(date +%s); while read -r -d + spec; do bash ./hold.sh $spec || exit 1; done <<< "$1+"; echo "held $(($(date +%s) - s)) s"' _ "$line" < /dev/null >> queue14.err 2>&1; s=$?
    echo "$line exit $s after $(($(date +%s) - t)) s with the wait, $(date -u +%T), $(tail -1 queue14.err)" >> queue14.log; sleep 3
done < "$1"
echo "queue $1 done" >> queue14.log
