#!/bin/bash
# One lock hold, untimed: every corpus by each config once, its objects kept for the links (T/objects), the tape path's
# reasons for leaving a unit logged (BUSTER_TEST_TAPE_BAILS), and how many objects the tape path wrote (their .comment).
set -uo pipefail
. "$(dirname "$0")/common.sh"
inner()
{
    snapshot before
    for corpus in sqlite lua musl empty; do
        for c in $(configs_of $corpus); do
            o=$TS/objects/$corpus/$c
            rm -rf "${o:?}" && mkdir -p $o
            log=$R/results/census/$corpus.$c.bails
            : > $log
            BUSTER_TEST_TAPE_BAILS=$log $W/runlist -C $o -s $R/results/census/$corpus.$c.status $R/lists/$corpus.$c > $R/results/census/$corpus.$c.wall 2> $R/results/census/$corpus.$c.stderr
            n=0; t=0
            for f in $o/*.o; do n=$((n + 1)); readelf -p .comment $f 2>/dev/null | grep -q 'buster tape' && t=$((t + 1)); done
            printf '%s\t%s\tobjects %s\tby the tape path %s\tbails %s\tstderr bytes %s\n' $corpus $c $n $t $(wc -l < $log) $(wc -c < $R/results/census/$corpus.$c.stderr) >> $R/results/census/summary.tsv
        done
    done
    snapshot after
}
export -f inner snapshot configs_of
export W R T TS OPTION HEAD_COMMIT BASE_COMMIT SLICE
mkdir -p $R/results/census
: > $R/results/census/summary.tsv
$LOCK timeout -k 15 900 bash -c inner > $R/results/census/hold.log 2>&1
