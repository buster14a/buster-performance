#!/usr/bin/env bash
# #5368: where the remaining -MD cost on musl's batch goes, q3 p0: user and kernel instructions and cycles.
set -u
R=/home/david/buster-fast-bench/5301-claude; D=$R/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
export EXCLUSIVE_OWNER=claude-5368 EXCLUSIVE_TITLE="Wavefront #5368: replay under -MD" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5368
X=$HOME/buster-fast-bench/exclusive.sh
W=/dev/shm/5368-mdcost; rm -rf $W; mkdir -p $W; cd $W
mapfile -t MUSL < $R/deps/musl.list
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
for m in "" -MD; do
  $X timeout -k 5 300 taskset -c 2 perf stat -x, -r 15 -e instructions:u,instructions:k,cycles:u,cycles:k,task-clock $D/q3/buster-wf-cc-p0 $m "${MF[@]}" -c "${MUSL[@]}" > /dev/null 2> $D/logs/mdcost_q3${m:-_plain}.txt
done
$X timeout -k 5 300 taskset -c 2 strace -c -f -o $D/logs/mdcost_strace_md.txt $D/q3/buster-wf-cc-p0 -MD "${MF[@]}" -c "${MUSL[@]}" > /dev/null 2>&1
$X timeout -k 5 300 taskset -c 2 strace -c -f -o $D/logs/mdcost_strace_plain.txt $D/q3/buster-wf-cc-p0 "${MF[@]}" -c "${MUSL[@]}" > /dev/null 2>&1
rm -rf $W; echo MDCOST-DONE
