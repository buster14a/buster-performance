#!/bin/bash
# pad.sh TREE NAME SHIFT...: TREE's buster-ld objects linked again with SHIFT bytes of padding first in .text.
B=/home/user/buster/build/5897; T=$B/$1; N=$2; shift 2
L=$(ls -d /root/.cache/buster/toolchain/*/llvm-*/bin | head -1); cd $T/build/cmake/znver5 || exit 1
for s in "$@"; do
  printf '.section .text.pad,"axR",@progbits\n.p2align 4\n.fill %d,1,0xcc\n.section .note.GNU-stack,"",@progbits\n' $s > $B/gate/q$s.s; $L/clang -c $B/gate/q$s.s -o $B/gate/q$s.o
  $L/clang -no-pie -static -Wl,--wrap=__register_frame_info,--wrap=__deregister_frame_info --ld-path=$L/ld.lld -Wl,-O0 -Wl,-z,max-page-size=0x200000 -Wl,-e,buster_ld_entry $B/gate/q$s.o CMakeFiles/buster-ld.dir/Release/src/buster/compiler/buster_ld.c.o -o $B/gate/$N-$s -Wl,--push-state,--as-needed -lm -Wl,--pop-state -ldl || exit 1
done
