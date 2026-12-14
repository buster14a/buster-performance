#!/bin/bash
# Runs the probe with SCANNERS /proc scanners beside it; kills only the scanners it started.
scanners=$1; shift
pids=()
for ((i = 0; i < scanners; i++)); do ./scan.sh & pids+=($!); done
for t in "$@"; do ./etxtbsy_probe ./exit42 $t 3000 0 0; done
kill "${pids[@]}" 2>/dev/null
wait 2>/dev/null
