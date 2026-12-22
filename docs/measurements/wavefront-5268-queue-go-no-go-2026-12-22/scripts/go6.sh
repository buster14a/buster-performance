#!/bin/bash
cd "$(dirname "$0")"
run() { ./lock.sh timeout -k 5 110 "$@"; local s=$?; echo "$(date -u +%T) exit $s: $*"; [ $s = 0 ] || { echo "queue stopped"; exit 1; }; sleep 3; }
while pgrep -f '[p]ilot5.sh' > /dev/null; do sleep 2; done
for h in 1 2 3; do run ./confirm.sh musl 41 $h; run ./confirm.sh lua 41 $h; done; echo "queue done"
