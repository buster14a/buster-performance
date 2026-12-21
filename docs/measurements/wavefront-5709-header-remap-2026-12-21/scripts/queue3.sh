#!/bin/bash
# queue3.sh FILE: runs each line of FILE as one hold of the lock, one after another, 5 s apart; logs each line's exit
# status, taken on its own line before anything else runs; stops at the first line that fails, since every line
# needs the ones before it. Waits up to 3 h for the lock, then gives each command 540 s.
set -u
cd "$(dirname "$0")"
file=${1:?a queue file}
failed=0
while IFS= read -r line; do
    [[ -z $line || $line == \#* ]] && continue
    read -r -a words <<< "$line"
    echo "$(date -u +%FT%TZ) start: $line"
    timeout -k 5 10800 ./lock.sh timeout -k 5 540 "${words[@]}"
    status=$?
    echo "$(date -u +%FT%TZ) exit $status: $line"
    if ((status != 0)); then
        failed=1
        break
    fi
    sleep 5
done < "$file"
echo "$(date -u +%FT%TZ) queue done: $file failed=$failed"
