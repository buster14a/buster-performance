#!/bin/bash
# queue25.sh PLAN: one hold of the lock for each line of PLAN; its comparisons, separated by `+`, follow each other. A file STOP25 ends it.
cd "$(dirname "$0")" || exit 1
export EXCLUSIVE_OWNER=claude-6090 EXCLUSIVE_TITLE="Small functions inlined: compile time (#6090)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6090
while read -r line; do
    [ -e STOP25 ] && break
    t=$(date +%s); ~/buster-fast-bench/exclusive.sh timeout 125 bash -c 's=$(date +%s); while read -r -d + spec; do eval "$spec" || exit 1; done <<< "$1+"; echo "held $(($(date +%s) - s)) s"' _ "$line" < /dev/null >> queue25.err 2>&1; s=$?
    echo "$line exit $s after $(($(date +%s) - t)) s with the wait, $(date -u +%T), $(tail -1 queue25.err)" >> queue25.log; sleep 3
done < "$1"
echo "queue $1 done" >> queue25.log
