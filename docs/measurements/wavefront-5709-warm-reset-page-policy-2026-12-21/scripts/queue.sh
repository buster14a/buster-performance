#!/bin/bash
# queue.sh FILE: runs each line of FILE as one hold of the lock, one after another, 5 s apart; logs each line's exit.
set -u
cd "$(dirname "$0")"
file=${1:?a queue file}
while IFS= read -r line; do
    [[ -z $line || $line == \#* ]] && continue
    read -r -a words <<< "$line"
    echo "$(date -u +%FT%TZ) start: $line"
    timeout -k 5 3600 ./lock.sh timeout -k 5 540 "${words[@]}"
    echo "$(date -u +%FT%TZ) exit $?: $line"
    sleep 5
done < "$file"
echo "$(date -u +%FT%TZ) queue done: $file"
