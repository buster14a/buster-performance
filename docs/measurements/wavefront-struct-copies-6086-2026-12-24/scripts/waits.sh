#!/bin/bash
# waits.sh: cycles and loads that wait for an earlier store, medians of 5 runs
export LC_ALL=C; cd "$(dirname "$0")"; W=/dev/shm/6086w; mkdir -p $W
for a in o m k c; do for p in rad six; do
  for r in 1 2 3 4 5; do rm -f $W/x.rdi
    if [ $p = rad ]; then set -- ./prog/$a.rad.0 --rdi radbin_c0g --out:$W/x.rdi --thread_count:1; else set -- ./prog/$a.six.0; fi
    perf stat -x, -e cycles:u,instructions:u,ls_bad_status2.stli_other:u -o $W/st taskset -c 2 "$@" > /dev/null 2>&1; echo "$(grep -E 'cycles|instr|stli' $W/st | cut -d, -f1 | tr '\n' ' ')"
  done | sort -n | sed -n 3p | awk -v n="$p $a" '{printf "%-8s %8.1f M cycles %8.1f M instructions %7.2f M loads that wait\n", n, $1/1e6, $2/1e6, $3/1e6}'
done; done; rm -rf $W
