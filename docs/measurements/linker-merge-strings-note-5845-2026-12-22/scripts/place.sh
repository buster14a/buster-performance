#!/bin/bash
# place.sh: base's and head's buster-ld relinked from the build's own object with N bytes of padding first in .text.
D=$HOME/buster-fast-bench/5845-claude; T=$(ls -d ~/.cache/buster/benchpress-clang/efdd1dbd*/bin); export PATH=$PATH:$HOME/.cache/buster/build-tools/cmake-4.4.3-ninja-1.13.2/bin
mkdir -p $D/placed
for n in 0 16 32 48 1040 2080 3120 5136; do
    printf '.section .text,"ax",@progbits\n.balign 64\n.if %d\n.skip %d,0xcc\n.endif\n.section .note.GNU-stack,"",@progbits\n' $n $n > $D/placed/pad-$n.s; $T/clang -c $D/placed/pad-$n.s -o $D/placed/pad-$n.o || exit 1
    for b in base head; do cd $D/trees/$b/build/cmake/native || exit 1
        c=$(ninja -f build-Release.ninja -t commands buster-ld | tail -1); c=${c/ CMakeFiles\/buster-ld.dir/ $D/placed/pad-$n.o CMakeFiles/buster-ld.dir}; c=${c/-o Release\/buster-ld/-o $D/placed/$b-$n}
        eval "$c" || exit 1
        echo "$b-$n $(nm $D/placed/$b-$n | grep -m1 ' foreign_strings_merge\| t foreign_driver_link$') $(sha256sum < $D/placed/$b-$n | cut -c1-16)"
    done
done
