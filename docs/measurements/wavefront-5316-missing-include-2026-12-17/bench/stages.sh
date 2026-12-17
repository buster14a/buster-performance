#!/bin/sh
# stages.sh: builds base/head buster-wf (same flags) and runs --perf-stages 9 on sqlite3.c, hdrs.c and a musl unit.
set -e
CL=~/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
R=~/buster-fast-bench/5325-claude
O=$R/bench/bin
L=$R/bench/logs
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
mkdir -p $L
for arm in base head; do
  d=$R; [ $arm = base ] && d=$R-base
  $CL -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I$d/src $d/tools/wavefront/wf_driver.c -o $O/wf-$arm -lm
done
MUSL="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include"
for arm in base head head2 base2; do
  b=${arm%2}
  echo "=== $arm sqlite3.c"; taskset -c 2 $O/wf-$b --perf-stages 9 $C/sqlite/sqlite3.c /dev/shm/5325-ps.o -w -I$C/sqlite
  echo "=== $arm hdrs.c"; taskset -c 2 $O/wf-$b --perf-stages 9 $R/bench/hdrs.c /dev/shm/5325-ps.o -w
  echo "=== $arm musl stdio/vfprintf.c"; taskset -c 2 $O/wf-$b --perf-stages 9 $C/libc/musl/src/stdio/vfprintf.c /dev/shm/5325-ps.o $MUSL
done
