#!/bin/bash
set -uo pipefail
T=/dev/shm/wfs_pv; mkdir -p $T; cd $T
CL=~/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
for m in 0 1 2 3; do $CL -O2 -static -nostdlib -Wl,-e,entry -DMODE=$m ~/buster-fast-bench/4961-session/scripts/pv.c -o pv$m || exit 1; done
for m in 3 0 1 2; do
  ./pv$m; rc=$?
  out=$(taskset -c 2 perf stat -r 500 -x, -e cycles:u,cycles:k,page-faults ./pv$m 2>&1 >/dev/null)
  echo "mode $m rc=$rc $(echo "$out" | awk -F, '{ if ($3 ~ /page-faults/) printf "%s=%.1f ", $3, $1; else printf "%s=%.4fM ", $3, $1/1e6 }')"
done
cd /; rm -rf $T
