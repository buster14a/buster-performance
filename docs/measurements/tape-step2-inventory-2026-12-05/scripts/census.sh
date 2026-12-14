#!/bin/bash
# One lock hold a corpus, untimed: one.sh over every file of its list, JOBS at a time; then the lines in the list's order.
# usage: census.sh CORPUS...
set -uo pipefail
. "$(dirname "$0")/common.sh"
mkdir -p $W/results/census
for corpus in "$@"; do
    inner()
    {
        snapshot before
        cd $W/main && xargs -a $W/lists/$1 -d '\n' -P $JOBS -n 1 $W/scripts/one.sh $1 > $W/results/census/$1.raw
        echo "exit $?"
        snapshot after
    }
    export -f inner snapshot
    export W JOBS
    $LOCK timeout -k 15 540 bash -c "inner $corpus" > $W/results/census/$corpus.hold.log 2>&1
    LC_ALL=C sort -t "$(printf '\t')" -k1,1 $W/results/census/$corpus.raw > $W/results/census/$corpus.tsv
    rm -f $W/results/census/$corpus.raw
    rm -rf $W/work/$corpus
    echo "$corpus $(wc -l < $W/results/census/$corpus.tsv) of $(wc -l < $W/lists/$corpus)"
done
