#!/bin/bash
# build-link.sh DIR ARM DRIVER: radlink and radbin from DRIVER -O2, linked with 0, 16 and 32 bytes in front of the code
set -eu
d=$1; a=$2; drv=$3; o=$(mktemp -d); mkdir -p "$d"
rad=(-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
cd /home/user/w/inputs/raddebugger/build
"$drv" -O2 "${rad[@]}" ../src/linker/lnk.c -o $o/link.o & "$drv" -O2 "${rad[@]}" ../src/radbin/radbin_main.c -o $o/rad.o & wait
(cd $o && for s in $(find /home/user/w/inputs/raddebugger/src -name "blake3*unix.S"); do clang -c $s; done)
for p in 0 16 32; do
    printf '.section .text\n.p2align 4\n.skip %d, 0xcc\n.section .note.GNU-stack,"",@progbits\n' $p > "$o/pad.s"; clang -c "$o/pad.s" -o "$o/pad.o"
    clang "$o/pad.o" "$o/link.o" $o/blake3*unix.o -o $d/$a.link.$p -lpthread -lm -lrt -ldl; clang "$o/pad.o" "$o/rad.o" -o $d/$a.rad.$p -lpthread -lm -lrt -ldl
done; rm -rf $o; ls -la $d/$a.link.0 | awk '{print $5,$9}'
