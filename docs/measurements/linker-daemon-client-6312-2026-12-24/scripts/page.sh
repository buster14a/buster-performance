#!/bin/bash
# page.sh TREE NAME REST TOOLCHAIN: TREE's buster-ld linked at eight offsets over a page, with REST bytes more behind the start order
O=$PWD; cd $1/build/cmake/znver5-g0 || exit 1; N=$2; L=$4
for k in 0 1 2 3 4 5 6 7; do s=$((16 + 464 * k))
  printf '.section .text.pad,"axR",@progbits\n.p2align 4\n.globl pad_first\n.type pad_first,@function\npad_first:\n.fill %d,1,0xcc\n.size pad_first, . - pad_first\n.section .text.rest,"axR",@progbits\n.p2align 4\n.globl pad_rest\n.type pad_rest,@function\npad_rest:\n.fill %d,1,0xcc\n.size pad_rest, . - pad_rest\n.section .rodata.pad,"aR",@progbits\n.p2align 4\n.fill %d,1,1\n.section .note.GNU-stack,"",@progbits\n' $s $3 $s > $O/q.s
  (echo pad_first; cat ld-start-order.symbols; echo pad_rest) > $O/order; $L/clang -c $O/q.s -o $O/q.o
  $L/clang -no-pie -static -Wl,--wrap=__register_frame_info,--wrap=__deregister_frame_info --ld-path=$L/ld.lld -Wl,-O0 -Wl,-z,max-page-size=0x200000 -Wl,--symbol-ordering-file=$O/order -Wl,--no-warn-symbol-ordering -Wl,-e,buster_ld_entry $O/q.o CMakeFiles/buster-ld.dir/Release/src/buster/compiler/buster_ld.c.o -o $O/$N-$k -Wl,--push-state,--as-needed -lm -Wl,--pop-state -ldl || exit 1
done
