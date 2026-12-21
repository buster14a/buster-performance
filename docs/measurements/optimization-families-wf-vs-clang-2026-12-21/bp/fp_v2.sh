#!/bin/bash
# fp_v2.sh: the frame-pointer comparison with the base register as the only change (clang-O0-rspaddr), three rounds
# of cycles and one of each mechanism counter group, in one hold.
D=$HOME/buster-fast-bench/optfam-claude
L="clang-O0 clang-O0-rspaddr clang-O0-nofp clang-O0-remat wf"
for r in 61 62 63
do
    "$D/run_chunk_v1.sh" prog $r $L
done
"$D/run_chunk_v1.sh" mech 61 $L 0.0+be0
"$D/run_chunk_v1.sh" mech2 61 $L 0.0+be0
