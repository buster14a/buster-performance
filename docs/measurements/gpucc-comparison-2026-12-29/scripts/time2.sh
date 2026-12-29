#!/bin/bash
# time2.sh: acceptance of the zstd variant, then the plans, then the fast arms (15 rounds): all of buster-cc, and buster-opt but for FFmpeg.
R=$(cd "$(dirname "$0")" && pwd); cd $R; ulimit -c 0; PROJ="zstdu" ARMS="cc opt" RES=results3.txt ./accept.sh; python3 -I plan.py $R single,zlib,lua,zstdu,mbedtlsu,sqlite,ffmpegr && ./bin/split 15 fast.arms > out/time-fast.tsv; echo split $?; wc -l out/time-fast.tsv
