#!/bin/bash
# pads.sh TREE NAME: TREE's buster-ld linked by build.sh's own line at four 16-byte offsets of its code and read-only data
T=$1/build/cmake/znver5-g0; N=$2; L=$(ls -d /root/.cache/buster/toolchain/*/llvm-*/bin | head -1); O=$PWD; cd $T || exit 1
for s in 16 32 48 64; do
  printf '.section .text.pad,"axR",@progbits\n.p2align 4\n.globl pad_first\n.type pad_first,@function\npad_first:\n.fill %d,1,0xcc\n.size pad_first, . - pad_first\n.section .rodata.pad,"aR",@progbits\n.p2align 4\n.fill %d,1,1\n.section .note.GNU-stack,"",@progbits\n' $s $s > $O/q$s.s
  (echo pad_first; cat ld-start-order.symbols) > $O/order$s; $L/clang -c $O/q$s.s -o $O/q$s.o
  $L/clang -no-pie -static -Wl,--wrap=__register_frame_info,--wrap=__deregister_frame_info --ld-path=$L/ld.lld -Wl,-O0 -Wl,-z,max-page-size=0x200000 -Wl,--symbol-ordering-file=$O/order$s -Wl,--no-warn-symbol-ordering -Wl,-e,buster_ld_entry $O/q$s.o CMakeFiles/buster-ld.dir/Release/src/buster/compiler/buster_ld.c.o -o $O/$N-$s -Wl,--push-state,--as-needed -lm -Wl,--pop-state -ldl || exit 1
done
cp Release/buster-ld $O/$N
