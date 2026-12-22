#!/bin/bash
# final.sh BASE HEAD: main and head built Release, relinked at 8 placements (TEXT/RODATA bytes of padding first in .text and
# .rodata; 0/0 is the shipped binary), then one hold per input and mode. pie_o_1t also has --merge-strings (-ms), at 0/0.
D=$HOME/buster-fast-bench/5845-claude; cd $D || exit 2
export EXCLUSIVE_OWNER=claude-5845 EXCLUSIVE_TITLE="Linker: --merge-strings note (#5845)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5845
if [ "$1" = place ]; then
    T=$(ls -d ~/.cache/buster/benchpress-clang/efdd1dbd*/bin); export PATH=$PATH:$HOME/.cache/buster/build-tools/cmake-4.4.3-ninja-1.13.2/bin; mkdir -p final
    for p in 0/0 16/64 32/128 48/256 1040/640 2080/1216 3120/2112 5136/3136; do t=${p%/*}; r=${p#*/}
        printf '.section .text,"ax",@progbits\n.balign 64\n.if %d\n.skip %d,0xcc\n.endif\n.section .rodata,"a",@progbits\n.balign 64\n.if %d\n.skip %d,0x41\n.endif\n.section .note.GNU-stack,"",@progbits\n' $t $t $r $r > final/pad-$t.s; $T/clang -c final/pad-$t.s -o final/pad-$t.o || exit 1
        for b in base head; do cd $D/trees/$b/build/cmake/native || exit 1
            c=$(ninja -f build-Release.ninja -t commands buster-ld | tail -1); c=${c/ CMakeFiles\/buster-ld.dir/ $D/final/pad-$t.o CMakeFiles/buster-ld.dir}; c=${c/-o Release\/buster-ld/-o $D/final/$b-$t}
            eval "$c" 2>/dev/null || exit 1; echo "$b-$p $(sha256sum < $D/final/$b-$t | cut -c1-16)"; [ $t != 0 ] || cmp $D/final/$b-0 $D/trees/$b/build/buster-ld || echo "placement 0 is not the shipped $b"; cd $D
        done; done; exit 0
fi
for t in "base $1" "head $2"; do set -- $t
    (cd trees/$1 && git fetch -q --depth 1 origin $2 && git checkout -q --detach $2 && git rev-parse HEAD) || exit 1
    (cd trees/$1 && ~/buster-fast-bench/exclusive.sh timeout -k 15 600 ./build.sh --config Release) > logs/build2-$1.log 2>&1; echo "build $1 exit $?"
done
~/buster-fast-bench/exclusive.sh timeout -k 5 100 scripts/final.sh place 2>/dev/null; echo "place exit $?"
python3 scripts/lists2.py; sed -i 's#/placed/#/final/#' lists/*_1t.list lists/*_mt.list
for b in base head; do grep "^$b-0	" lists/pie_o_1t.list | sed "s#^$b-0	#$b-ms	#; s#final/$b-0	#&--merge-strings	#; s#pie_o-$b.out#pie_o-$b-ms.out#"; done > lists/ms; cat lists/ms >> lists/pie_o_1t.list
for i in "hello_1t 1000" "pie_o_1t 420" "abs_o_1t 450" "pie_g_1t 300" "hello_mt 900" "pie_o_mt 450" "abs_o_mt 450" "pie_g_mt 300"; do set -- $i
    ~/buster-fast-bench/exclusive.sh timeout -k 5 118 scripts/hold.sh $1 f1 $2 1 2>/dev/null; echo "$1 exit $?"; done; echo finished
