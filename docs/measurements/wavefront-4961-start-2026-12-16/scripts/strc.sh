#!/bin/bash
# usage: strc.sh NAME stdio|lstrlib -> per-system-call time of one compile (perf trace -s), and the madvise calls
set -uo pipefail
D=~/buster-fast-bench/4961-session
NAME="$1"; W="${2:-stdio}"
T=/dev/shm/wfs_strc; mkdir -p $T
printf '#include <stdio.h>\nint x;\n' > $T/stdio.c
B=$D/bin/$NAME-cc-p0
case $W in
  lstrlib) cd $D/corpora/lua-src; CMD="$B -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX lstrlib.c -o $T/o.o" ;;
  stdio) cd $T; CMD="$B -c -w stdio.c -o $T/o.o" ;;
esac
for i in 1 2 3; do $CMD; done
taskset -c 2 perf trace -s -- $CMD 2>&1 | grep -E "^ +[a-z_0-9]+ +[0-9]+" | sort -k4 -n -r | head -14
strace -e trace=madvise,getdents64,mmap $CMD 2>&1 | awk '{sub(/0x[0-9a-f]+/, "ADDR"); print}' | cut -c1-110 | sort | uniq -c | sort -rn | head -14
cd /; rm -rf $T
