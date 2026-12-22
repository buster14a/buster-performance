#!/bin/bash
cd "$(dirname "$0")"
run() { ./lock.sh timeout -k 5 300 "$@"; local s=$?; echo "$(date -u +%T) exit $s: $*"; [ $s = 0 ] || { echo "queue stopped"; exit 1; }; sleep 3; }
run ./pilot5.sh musl 31; run ./pilot5.sh lua 31; echo "queue done"
