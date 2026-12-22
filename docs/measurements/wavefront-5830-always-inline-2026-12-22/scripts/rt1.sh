#!/bin/bash
# rt1.sh OUT BIN...: radbin on raddbg_c0g, CPU 2, 9 interleaved rounds
W=$(dirname $(realpath $0)); O=$1; shift; mkdir -p $W/home /dev/shm/ai5830; : > $O
for r in 1 2 3 4 5 6 7 8 9; do
 set -- "${@:2}" "$1"
 for b in "$@"; do
  HOME=$W/home perf stat -x, -e cycles:u,instructions:u,branch-misses:u -o /dev/shm/ai5830/s taskset -c 2 $W/$b --rdi $W/raddbg_c0g --out:/dev/shm/ai5830/$b.rdi --thread_count:1 >/dev/null 2>&1; rc=$?
  echo "$r $b $rc $(awk -F, '/cycles|instr|branch/{printf "%s ",$1}' /dev/shm/ai5830/s)" >> $O
 done
done
sha256sum /dev/shm/ai5830/*.rdi | cut -c1-16,65- >> $O; rm -rf /dev/shm/ai5830
