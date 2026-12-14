#!/bin/bash
# loaded.sh HOGS SCANNERS -- COMMAND...: runs COMMAND with HOGS busy loops and SCANNERS /proc scanners beside it, and
# kills only the processes it started.
hogs=$1; scanners=$2; shift 3
pids=()
for ((i = 0; i < hogs; i++)); do (while :; do :; done) & pids+=($!); done
for ((i = 0; i < scanners; i++)); do ../probe/scan.sh & pids+=($!); done
"$@"
kill "${pids[@]}" 2>/dev/null
wait 2>/dev/null
