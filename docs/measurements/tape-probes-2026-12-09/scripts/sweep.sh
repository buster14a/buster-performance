#!/usr/bin/env bash
# sweep.sh OUT.tsv [first] [last]: every kind `gen list` names, 20 a hold of the 9700X's lock.
set -u
cd -- "$(dirname -- "$0")"
out=$1
first=${2:-1}
last=${3:-100000}
mapfile -t items < <(./gen list | sed -n "${first},${last}p" | awk '{ print $1 ":" $2 }')
total=${#items[@]}
at=0
while [ "$at" -lt "$total" ]; do
    EXCLUSIVE_OWNER=claude-tape-probes EXCLUSIVE_TITLE='tape path scaling probes' EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLntrHihLRyddv51fbsu \
        ~/buster-fast-bench/exclusive.sh timeout -k 5 150 ./run.sh "${PROBE_COMPILER:-./compiler-5edd8062}" "$out" "${items[@]:at:20}"
    at=$((at + 20))
done
echo done >> "$out.done"
