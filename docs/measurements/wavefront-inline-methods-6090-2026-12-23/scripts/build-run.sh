#!/bin/bash
# build-run.sh ARM DRIVER: radbin and loops from DRIVER -O2 (clang for the arm c), linked with 0, 16 and 32 bytes in front of the code.
set -eu
a=$1; drv=$2; B=/home/user/w/bench2; o=$B/prog-build/run-$a; mkdir -p "$o" $B/ship5/prog
rad=(-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
"$drv" -O2 -w -c $B/loops.c -o "$o/loops.o"
[ $a = c ] || (cd /home/user/w/inputs/raddebugger/build && "$drv" -O2 "${rad[@]}" ../src/radbin/radbin_main.c -o "$o/radbin.o")
for p in 0 16 32; do
    printf '.section .text\n.p2align 4\n.skip %d, 0xcc\n.section .note.GNU-stack,"",@progbits\n' $p > "$o/pad.s"; clang -c "$o/pad.s" -o "$o/pad.o"
    clang "$o/pad.o" "$o/loops.o" -o $B/ship5/prog/$a.loops.$p
    [ $a = c ] || clang "$o/pad.o" "$o/radbin.o" -o $B/ship5/prog/$a.rad.$p -lpthread -lm -lrt -ldl
done
echo "$a: $(sha256sum < $B/ship5/prog/$a.loops.0 | cut -c1-12)"
