#!/bin/bash
# time_ref2.sh: FFmpeg with gcc -O0 on 15 threads (2 rounds). clang 23 refuses libavfilter/vf_v360.c there (a chained comparison), so it has no time.
R=$(cd "$(dirname "$0")" && pwd); cd $R; python3 -I plan.py $R ffmpegr; grep gcc ref.arms > ref2.arms; ./bin/split 2 ref2.arms > out/time-ref2.tsv; echo split $?; rm -rf /dev/shm/gpucc-study
