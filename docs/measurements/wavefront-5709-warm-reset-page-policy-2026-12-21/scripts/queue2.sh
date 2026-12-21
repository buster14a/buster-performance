#!/bin/bash
# queue2.sh FILE: runs each line of FILE as one hold of the lock, one after another, 5 s apart; logs each line's exit
# status. (queue.sh logged `date`'s status, always 0, in place of the command's: its "exit 0" lines say nothing.)
set -u
cd "$(dirname "$0")"
file=${1:?a queue file}
while IFS= read -r line; do
    [[ -z $line || $line == \#* ]] && continue
    read -r -a words <<< "$line"
    echo "$(date -u +%FT%TZ) start: $line"
    timeout -k 5 3600 ./lock.sh timeout -k 5 540 "${words[@]}"
    status=$?
    echo "$(date -u +%FT%TZ) exit $status: $line"
    sleep 5
done < "$file"
echo "$(date -u +%FT%TZ) queue done: $file"
