#!/usr/bin/env bash
set -euo pipefail
test "${BUSTER_9700X_HELD:-}" = 1
snapshot() {
    date -u +%FT%TZ
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n '1,10p'
}
snapshot
trap snapshot EXIT
test "$1" = --sweep && test "$2" = hold
./wf_bench "$@"
