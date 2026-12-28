#!/bin/bash
# arms M H S C: user and kernel cycles and instructions of musl's batch and c-testsuite's, interleaved
cd "$(dirname "$0")"; D=$PWD; I=$(readlink -f ../claude-6625-sweep-771cc16fe634bab0/wavefront-inputs); O=/dev/shm/a6625; mkdir -p $O/m $O/c; : > out.txt
c=$I/corpus
MU=(); while read -r f; do b=${f#*/src/}; d=${b%%/*}; n=${f##*/}; [ -e "$c/libc/musl/src/$d/x86_64/$n" ] && [[ $f != */x86_64/* ]] && continue; MU+=("$f"); done < <(ls $c/libc/musl/src/*/*.c $c/libc/musl/src/*/x86_64/*.c); echo "${#MU[@]} units" >> out.txt
CT=($I/c-testsuite/tests/single-exec/*.c)
for r in $(seq 0 29); do for a in M H K K H M; do
 cd $O/m; perf stat -x, -o $O/p -e cycles:u,cycles:k,instructions:u,instructions:k taskset -c 2 $D/$a.bin -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$c/libc/musl/arch/x86_64 -I$c/libc/musl/arch/generic -I$c/musl-generated/obj/src/internal -I$c/libc/musl/src/include -I$c/libc/musl/src/internal -I$c/musl-generated/obj/include -I$c/libc/musl/include -c "${MU[@]}" 2>$O/err || echo "fail $a $(head -c 200 $O/err)" >> $D/out.txt
 echo "musl $a $r $(grep -v '^#' $O/p | cut -d, -f1 | tr '\n' ' ')" >> $D/out.txt
 cd $O/c; perf stat -x, -o $O/p -e cycles:u,cycles:k,instructions:u,instructions:k taskset -c 2 $D/$a.bin -w -c "${CT[@]}" 2>$O/err || echo "fail $a $(head -c 200 $O/err)" >> $D/out.txt
 echo "ctest $a $r $(grep -v '^#' $O/p | cut -d, -f1 | tr '\n' ' ')" >> $D/out.txt
done; done; rm -r $O
