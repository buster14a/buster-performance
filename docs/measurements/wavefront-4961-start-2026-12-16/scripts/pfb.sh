#!/bin/bash
# usage: pfb.sh NAME -> page faults of the musl batch: count, by function, and system call counts
set -uo pipefail
D=~/buster-fast-bench/4961-session
NAME="$1"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
T=/dev/shm/wfs_pfb; mkdir -p $T; cd $T
CMD="$D/bin/$NAME-cc-p0 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c $(cat $D/musl_files.txt | tr '\n' ' ')"
$CMD; $CMD
taskset -c 2 perf stat -x, -e cycles:u,cycles:k,page-faults $CMD 2>&1 | awk -F, '{print $3, $1}'
perf record -q -e page-faults -c 1 -o $T/perf.data $CMD > /dev/null 2>&1
perf report -i $T/perf.data --stdio --no-children --sort symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | head -16
strace -c $CMD 2>&1 | awk '$4 ~ /^[0-9]+$/ {printf "%s:%s ", $NF, $4}'; echo
cd /; rm -rf $T
