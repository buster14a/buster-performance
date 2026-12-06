#!/bin/bash
# run-par2.sh NAME: whole builds of large units, by one thread and piped, main against K's binary at its default (the
# thread after the generator's first window): sqlite3.c 30 times (setup.sh's list three times) and RAD's five six
# times (run-rad.sh's list), with 15 jobs (every online CPU) and 8; after run-par.sh (each step its own lock hold).
set -uo pipefail
cd "$(dirname "$0")"
. ./common.sh
name=$1
until grep -q all-done $W/results/run-par.log 2>/dev/null; do sleep 20; done
for label in main kenv; do
    for mode in one pipe; do
        cat $W/lists/sqlite.$label.$mode $W/lists/sqlite.$label.$mode $W/lists/sqlite.$label.$mode > $W/lists/sqlite30.$label.$mode
        for i in 1 2 3 4 5 6; do cat $W/lists/rad.$label.$mode; done > $W/lists/rad6.$label.$mode
    done
done
parallel=(main:one main:pipe kenv:one kenv:pipe)
for corpus in sqlite30 rad6; do
    for jobs in 15 8; do ./parallel-job.sh $name $corpus $jobs 15 "${parallel[@]}"; done
done
./summarize.sh $name > $W/results/$name/summary.tsv
echo all-done $(date -Is)
