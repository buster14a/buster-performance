#!/usr/bin/env bash
# #5301: main (a00a9e09) vs head p11 (hooks compacted): counters on hello and the musl batch, then pair timings.
set -u
D=/home/david/buster-fast-bench/5301-claude/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5301-r13
export EXCLUSIVE_OWNER=claude-5301 EXCLUSIVE_TITLE="Wavefront #5301: main vs head timing" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5301
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W && cd $W
printf '#include <stdio.h>\nint main(void) { puts("hello"); return 0; }\n' > hello.c
mapfile -t MUSL < $B/musl1336.list
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
for p in 0 1040; do for arm in m8 p11; do
    $X timeout -k 5 300 taskset -c 2 perf stat -x, -r 200 -e instructions:u,cycles:u,instructions:k,page-faults,branch-misses:u $D/$arm/buster-wf-cc-p$p -c hello.c -o $W/h.o > /dev/null 2> $D/logs/pstat13_hello_${arm}_p$p.txt
    $X timeout -k 5 300 taskset -c 2 perf stat -x, -r 20 -e instructions:u,cycles:u,instructions:k,page-faults,branch-misses:u $D/$arm/buster-wf-cc-p$p "${MF[@]}" -c "${MUSL[@]}" > /dev/null 2> $D/logs/pstat13_musl_${arm}_p$p.txt
    echo "PSTAT $arm p$p"
done; done
rm -rf $W
cd $D && sed -e 's/pr:p9:/pr:p11:/g; s/prMD:p9:/prMD:p11:/g; s/musl1336_9 /musl1336_13 /; s/hello9 /hello13 /; s/sqlite3_9 /sqlite3_13 /' bench9.sh > bench13.sh && chmod +x bench13.sh && ./bench13.sh > bench13.log 2>&1
echo ALL-DONE
