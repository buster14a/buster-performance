#!/bin/bash
# fp_v1.sh: three rounds of the frame-pointer comparison in one hold: clang -O0, the same without frame pointers,
# the same with the frame pointer recomputed after calls, and Wavefront, on the three programs.
D=$HOME/buster-fast-bench/optfam-claude
for r in 51 52 53
do
    "$D/run_chunk_v1.sh" prog $r wf clang-O0 clang-O0-nofp clang-O0-remat 0.0+be0 clang-O0-remat clang-O0-nofp clang-O0 wf
done
