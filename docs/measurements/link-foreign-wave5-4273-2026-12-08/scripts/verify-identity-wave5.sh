#!/bin/bash
set -e
D=$HOME/buster-fast-bench/4273-antigravity
count=0
for inp in hello_pie hello_static sqlite_o sqlite_g raddbg synth_o synth_g buster_self synthcpp_o synthcpp_g; do
  for mode in 1t mt; do
    mkdir -p /dev/shm/4273-antigravity/$inp
    for who in base wave5 buster_ld; do
      key=$who; [ "$mode" = 1t ] && key=${who}_1t
      line=$(grep -P "^$key\t" $D/lists/wave5/$inp.$mode.list)
      IFS=$'\t' read -r -a f <<< "$line"
      pin=(); [ "${f[1]}" != all ] && pin=(taskset -c "${f[1]}")
      (cd "${f[2]}" && "${pin[@]}" "${f[@]:3}" > /dev/null 2>&1)
    done
    suf=""; [ "$mode" = 1t ] && suf="_1t"
    for who in wave5 buster_ld; do
      cmp -s /dev/shm/4273-antigravity/$inp/base${suf}.out /dev/shm/4273-antigravity/$inp/${who}${suf}.out || { echo "MISMATCH $inp.$mode.$who"; exit 1; }
      h=$(sha256sum /dev/shm/4273-antigravity/$inp/${who}${suf}.out | awk '{print $1}')
      count=$((count + 1))
      echo "MATCH $count $inp.$mode.$who $h"
    done
    rm -rf /dev/shm/4273-antigravity/$inp
  done
done
echo "ALL_IDENTICAL ($count/40)"
