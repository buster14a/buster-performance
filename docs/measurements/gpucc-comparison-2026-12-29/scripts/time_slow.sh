#!/bin/bash
# time_slow.sh: FFmpeg with buster-opt (5 rounds), then gcc and clang -O0 on 15 threads (3 rounds; FFmpeg's among them).
R=$(cd "$(dirname "$0")" && pwd); cd $R; ulimit -c 0; python3 -I plan.py $R single,zlib,lua,zstdu,mbedtlsu,sqlite,ffmpegr; ./bin/split 5 slow.arms > out/time-slow.tsv; echo split $?; grep -v ffmpegr ref.arms > ref1.arms; grep ffmpegr ref.arms > ref2.arms; ./bin/split 5 ref1.arms > out/time-ref1.tsv; echo split $?; ./bin/split 1 ref2.arms > out/time-ref2.tsv; echo split $?; rm -rf /dev/shm/gpucc-study
