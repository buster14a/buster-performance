#!/bin/bash
# Launch one build, check or complete interleaved comparison on benchpress.
set -eu
if [[ $1 != --held ]]; then
    export EXCLUSIVE_OWNER=codex-6430 EXCLUSIVE_TITLE='L0 compiler CPU study'
    export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6430
    exec "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 115 bash "$0" --held "$@"
fi
shift
snapshot() {
    date -u +%FT%TZ
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head
}
export LC_ALL=C TMPDIR=$PWD/temp
mkdir -p "$TMPDIR"
printf 'command'; printf ' %q' "$@"; printf '\n'
snapshot
trap snapshot EXIT
"$@"
