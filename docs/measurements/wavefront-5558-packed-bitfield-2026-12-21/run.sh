#!/bin/bash
set -u
D=/home/david/buster-fast-bench/5558-claude
CL=/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
export EXCLUSIVE_OWNER=claude-5558 EXCLUSIVE_TITLE="Wavefront packed bit-fields crossing their unit (#5558)" EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLntGJKnHm8fQ6h2Gh3V
X=/home/david/buster-fast-bench/exclusive.sh
cd "$D" || exit 1
for arm in base head; do
  $X timeout -k 5 300 $CL -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -I$arm/src $arm/tools/wavefront/wf_cc.c -o $D/buster-wf-cc-$arm
  status=$?
  echo "build $arm exit $status"
  [ $status -eq 0 ] || exit 1
done
$X timeout -k 5 120 $CL -O2 -Wall -Wextra -Werror head/tools/wavefront/wf_bench.c -o $D/wf_bench -lm
status=$?
echo "build wf_bench exit $status"
[ $status -eq 0 ] || exit 1
./buster-wf-cc-base --version > /dev/null 2>&1; echo "base version exit $?"
sha256sum buster-wf-cc-base buster-wf-cc-head
$X timeout -k 5 900 bash -c "cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; ./buster-wf-cc-base -c -w inputs/sqlite3.c -o /dev/shm/5558-base.o && ./buster-wf-cc-head -c -w inputs/sqlite3.c -o /dev/shm/5558-head.o && cmp /dev/shm/5558-base.o /dev/shm/5558-head.o && echo objects identical; ./wf_bench --reps 31 --bytes 9507037 --raw $D/pair.raw --pair -- base ./buster-wf-cc-base -c -w inputs/sqlite3.c -o /dev/shm/5558-a.o ::: head ./buster-wf-cc-head -c -w inputs/sqlite3.c -o /dev/shm/5558-b.o; echo wf_bench exit \$?; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; rm -f /dev/shm/5558-*.o"
echo "done"
