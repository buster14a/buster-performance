#!/bin/bash
# One lock hold, untimed: every list once by each path with its log of reasons (BUSTER_TEST_TAPE_BAILS for --tape,
# BUSTER_TEST_DIRECT_BAILS for the default), so that the counts of units each path writes and leaves are on record.
set -uo pipefail
. "$(dirname "$0")/common.sh"
inner()
{
    snapshot before
    for corpus in $CORPORA; do
        for c in $CONFIGS; do
            o=$T/census/$corpus/$c
            mkdir -p $o
            log=$W/results/census/$corpus.$c.bails
            : > $log
            if [ $c = tape ]; then
                BUSTER_TEST_TAPE_BAILS=$log $W/runlist -C $o -s $W/results/census/$corpus.$c.status $W/lists/$corpus.$c
            else
                BUSTER_TEST_DIRECT_BAILS=$log $W/runlist -C $o -s $W/results/census/$corpus.$c.status $W/lists/$corpus.$c
            fi
        done
    done
    snapshot after
}
export -f inner snapshot
export W T CORPORA CONFIGS
mkdir -p $W/results/census
$LOCK timeout -k 15 600 bash -c inner > $W/results/census/hold.log 2>&1
touch $W/results/census/done
