#!/usr/bin/env bash
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
CLANG=/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
Z="$DIR/zero"
"$CLANG" -O2 -static "$Z/zerocost.c" -o "$Z/zerocost"
run() {
  local line
  line=$(taskset -c 2 perf stat -r 15 -x, -e cycles:u -e cycles:k -e page-faults -- "$Z/zerocost" "$@" 2>&1 >/dev/null | awk -F, '{ if ($3 ~ /faults/) printf "faults=%d ", $1; else printf "%s=%.3fM ", $3, $1/1e6 }')
  echo "$*: $line"
}
for mb in 2 8 32 64; do
  run none $mb
  run thp $mb
  run small $mb
  run populate $mb
done
run sparse 64 16
run sparse 64 64
run sparse 64 256
grep -E "thp_fault_alloc|thp_fault_fallback " /proc/vmstat
