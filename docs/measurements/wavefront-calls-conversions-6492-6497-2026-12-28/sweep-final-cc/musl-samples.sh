#!/bin/bash
# wm.sh ROUNDS SWEEPDIR OUT [OPTIONS]: cycle samples of base and head at each placement, on musl's 1,336 files in one process, folded by arm and address
cd "$(dirname "$0")"; N=$1; D=$2; O=$3; shift 3; W=/dev/shm/claude-6712-w; mkdir $W || exit 1; trap "rm -rf $W" EXIT; M=$D/wavefront-inputs/corpus/libc/musl; G=$D/wavefront-inputs/corpus/musl-generated/obj
A=(); for a in base head; do for p in $(ls $D/$a); do for i in 0 1; do cp $D/$a/$p/buster-cc $W/${a:0:1}-$p-$i; done; A+=(${a:0:1}-$p); done; done
sed "s#^/tmp/wf-inputs/corpus/libc/musl#$M#" files.txt > $W/files; mkdir $W/out
cat > $W/loop.sh <<IN
cd $W/out; F=(\$(cat $W/files)); X=("\$@"); A=(${A[*]})
for ((r = 0; r < $N; r++)); do for a in \$(printf '%s\n' "\${A[@]}" | shuf --random-source=<(yes \$r)); do $W/\$a-\$((r % 2)) "\${X[@]}" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$G/src/internal -I$M/src/include -I$M/src/internal -I$G/include -I$M/include -c "\${F[@]}"; done; done
IN
taskset -c 3 perf record -q -e cycles -c 200003 -o $W/p.data -- bash $W/loop.sh "$@" 2>$O.err
perf script -i $W/p.data -F comm,ip 2>/dev/null | awk '{sub(/-[0-9]+$/,"",$1); n[$1" "$2]++} END{for(k in n) print k, n[k]}' > $O; echo ok > $O.done
