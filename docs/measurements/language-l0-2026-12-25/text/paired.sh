#!/bin/bash
# Fail the comparison before the first sample if a binary fails the corpus.
set -euo pipefail
rounds=$1
shift
for arm in "$@"; do
    taskset -c 2 "bin/$arm-test" inputs/all/*.bbb
done
exec bash text/run.sh "$rounds" "$@"
