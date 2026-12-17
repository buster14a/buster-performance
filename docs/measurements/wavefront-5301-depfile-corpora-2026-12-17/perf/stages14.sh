#!/usr/bin/env bash
# #5301: --perf-stages, main (a00a9e09) vs head (ff5076b8), buster-wf built identically; one grant per run.
set -u
D=/home/david/buster-fast-bench/5301-claude/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
W=/dev/shm/5301-st14
export EXCLUSIVE_OWNER=claude-5301 EXCLUSIVE_TITLE="Wavefront #5301: main vs head timing" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5301
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W && cd $W
printf '#include <stdio.h>\nint main(void) { puts("hello"); return 0; }\n' > hello.c
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
for arm in m8 p11; do
    $X timeout -k 5 300 taskset -c 2 $D/$arm-wf --perf-stages 5 hello.c $W/h.o > $D/logs/stages14_hello_$arm.txt 2>&1
    $X timeout -k 5 300 taskset -c 2 $D/$arm-wf --perf-stages 5 $C/sqlite/sqlite3.c $W/s.o -w -I$C/sqlite > $D/logs/stages14_sqlite3_$arm.txt 2>&1
    $X timeout -k 5 300 taskset -c 2 $D/$arm-wf --perf-stages 5 $C/libc/musl/src/stdio/vfprintf.c $W/v.o "${MF[@]}" > $D/logs/stages14_vfprintf_$arm.txt 2>&1
    echo "STAGES $arm"
done
rm -rf $W
echo ALL-DONE
