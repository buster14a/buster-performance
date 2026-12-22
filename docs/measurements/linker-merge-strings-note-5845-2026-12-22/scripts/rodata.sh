#!/bin/bash
# rodata.sh: base's and head's buster-ld relinked with N bytes first in .rodata (none in .text), then pie_o on one lane.
D=$HOME/buster-fast-bench/5845-claude; T=$(ls -d ~/.cache/buster/benchpress-clang/efdd1dbd*/bin); export PATH=$PATH:$HOME/.cache/buster/build-tools/cmake-4.4.3-ninja-1.13.2/bin
P="0 64 128 256 640 1216 2112 3136"; : > $D/lists/rodata.list
for n in $P; do
    printf '.section .rodata,"a",@progbits\n.balign 64\n.if %d\n.skip %d,0x41\n.endif\n.section .note.GNU-stack,"",@progbits\n' $n $n > $D/placed/ro-$n.s; $T/clang -c $D/placed/ro-$n.s -o $D/placed/ro-$n.o || exit 1
    for b in base head; do cd $D/trees/$b/build/cmake/native || exit 1
        c=$(ninja -f build-Release.ninja -t commands buster-ld | tail -1); c=${c/ CMakeFiles\/buster-ld.dir/ $D/placed/ro-$n.o CMakeFiles/buster-ld.dir}; c=${c/-o Release\/buster-ld/-o $D/placed/$b-ro$n}
        eval "$c" 2>/dev/null || exit 1
        grep "^$b-0	" $D/lists/pie_o_1t.list | sed "s#^$b-0	#$b-ro$n	#; s#placed/$b-0#placed/$b-ro$n#" >> $D/lists/rodata.list
    done
done
cd $D; mkdir -p /dev/shm/5845-claude; bin/linkbench lists/rodata.list 3 400 1 55 warm 5845 2>&1 > results/rodata.tsv | grep median; rm -rf /dev/shm/5845-claude
