#!/bin/bash
# run-base.sh: main's baseline, detached, each step its own lock hold: the bake, the lists, the census, then each
# corpus's rounds by one thread on CPU 3 and piped on one core's two threads (3,11) and two cores (3,4).
set -uo pipefail
cd "$(dirname "$0")"
. ./common.sh
[ -x $T/bin/main ] || ./bake.sh main
./setup.sh main
echo setup-done $(date -Is)
./census.sh base main
echo census-done $(date -Is)
for corpus in empty lua sqlite; do ./compile-job.sh base $corpus 11 main:one:3 main:pipe:3,11 main:pipe:3,4; done
./compile-job.sh base musl 5 main:one:3 main:pipe:3,11 main:pipe:3,4
./summarize.sh base > $W/results/base/summary.tsv
echo all-done $(date -Is)
