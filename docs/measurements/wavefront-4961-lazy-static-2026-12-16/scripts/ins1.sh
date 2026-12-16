#!/bin/bash
# usage: ins1.sh "NAMES" musl|lua -> exact user instruction count of one batch run per build (deterministic)
set -uo pipefail
D=~/buster-fast-bench/4961-session
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
W="$2"; mkdir -p /dev/shm/wfs_ins1 && cd /dev/shm/wfs_ins1
if [ "$W" = lua ]; then ARGS="-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $(ls $D/corpora/lua-src/*.c | grep -v /luac.c | tr '\n' ' ')"
else ARGS="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c $(cat $D/musl_files.txt | tr '\n' ' ')"; fi
for n in $1; do
  echo "$n $(taskset -c 2 perf stat -x, -e instructions:u $D/bin/$n-cc-p0 $ARGS 2>&1 | awk -F, '{print $1}')"
done
cd / && rm -rf /dev/shm/wfs_ins1
