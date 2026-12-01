#!/usr/bin/env bash
# ibs.sh OUT RUNS NAMES...: one hold: RUNS rounds of IBS fetch samples (ASLR off, padding 0, period 20000) of each
# exe/st-NAME-s0, interleaved, then each perf.data to TSV (ibs2tsv.sh's format).
set -u
. $(dirname $0)/common.sh
out=$W/$1 runs=$2; shift 2
mkdir -p $out
for r in $(seq 1 $runs); do
    for t in "$@"; do
        st_perf $W/exe/st-$t-s0 $out/ibs-$t-$r.data record -q --raw-samples -e ibs_fetch/swfilt=1/u -c 20000 || echo "ibs $t $r failed"
    done
done
$W/ibs2tsv.sh $out/ibs-*.data > $out/tsv.txt
rm -f $out/ibs-*.data
