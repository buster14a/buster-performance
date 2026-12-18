#!/usr/bin/env bash
set -u
R=/home/david/buster-fast-bench/5301-claude; D=$R/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
export EXCLUSIVE_OWNER=claude-5368 EXCLUSIVE_TITLE="Wavefront #5368: replay under -MD" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5368
X=$HOME/buster-fast-bench/exclusive.sh
W=/dev/shm/5368-mdprof; rm -rf $W; mkdir -p $W; cd $W
mapfile -t MUSL < $R/deps/musl.list
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
for m in plain -MD; do a=(); [ $m = -MD ] && a=(-MD)
$X timeout -k 5 300 bash -c 'for i in 1 2 3 4 5 6 7 8; do taskset -c 2 perf record -q -e instructions:u -c 20000 -o '$W'/p$i.data '$D'/q3/buster-wf-cc-p0 "$@" > /dev/null 2>&1; done' _ "${a[@]}" "${MF[@]}" -c "${MUSL[@]}"
for i in 1 2 3 4 5 6 7 8; do perf report -q -i $W/p$i.data --no-children --sort sym 2>/dev/null; done | awk '{gsub("%","",$1); s[$NF]+=$1} END {for (k in s) printf "%7.2f %s\n", s[k]/8, k}' | sort -rn | head -25 > $D/logs/mdprof_$m.txt
rm -f $W/*.data; done
rm -rf $W; echo MDPROF-DONE
