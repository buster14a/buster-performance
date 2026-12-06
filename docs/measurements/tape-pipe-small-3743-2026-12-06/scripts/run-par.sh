#!/bin/bash
# run-par.sh NAME: the whole musl build as committed (K's binary at its default: the thread after the generator's first
# window) against main, by one thread and piped, with 15 jobs (every online CPU of the 9700X: 16 threads, CPU 10
# offline) and 8; after run-rad.sh has finished (each step its own lock hold).
set -uo pipefail
cd "$(dirname "$0")"
. ./common.sh
name=$1
until grep -q all-done $W/results/run-rad.log 2>/dev/null; do sleep 20; done
parallel=(main:one main:pipe kenv:one kenv:pipe)
for jobs in 15 8; do ./parallel-job.sh $name musl $jobs 20 "${parallel[@]}"; done
./summarize.sh $name > $W/results/$name/summary.tsv
echo all-done $(date -Is)
