#!/bin/bash
# List 3's -g: of the units the tape path writes without -g (census/CORPUS.tsv's sixth field), which it also writes
# with `-g --tape`. One lock hold a corpus, untimed, JOBS at a time.  usage: g.sh CORPUS...
set -uo pipefail
. "$(dirname "$0")/common.sh"
mkdir -p $W/results/g $W/lists/g
for corpus in "$@"; do
    awk -F '\t' '$6 == 1 { print $1 }' $W/results/census/$corpus.tsv > $W/lists/g/$corpus
    inner()
    {
        snapshot before
        cd $W/main && xargs -a $W/lists/g/$1 -d '\n' -P $JOBS -n 1 $W/scripts/g-one.sh $1 > $W/results/g/$1.raw
        echo "exit $?"
        snapshot after
    }
    export -f inner snapshot
    export W JOBS
    $LOCK timeout -k 15 540 bash -c "inner $corpus" > $W/results/g/$corpus.hold.log 2>&1
    LC_ALL=C sort -t "$(printf '\t')" -k1,1 $W/results/g/$corpus.raw > $W/results/g/$corpus.tsv
    rm -f $W/results/g/$corpus.raw
    rm -rf $W/work/g-$corpus
    echo "$corpus $(wc -l < $W/results/g/$corpus.tsv) of $(wc -l < $W/lists/g/$corpus)"
done
echo done
