#!/bin/sh
# One hold: the filter's store forms, every build, placement and offset, twice.
set -eu
cd "$(dirname "$0")"
for rep in 1 2; do
    for arch in znver5 v4; do
        for pad in 32 0 48 16; do
            for shift in 0 4; do
                taskset -c 2 binx/s0-$arch-$pad time $shift extra $rep$pad > outx/$arch-$pad-$shift-$rep.tsv
            done
        done
    done
done
