#!/usr/bin/env bash
# bisect: which earlier unit makes if_freenameindex.d list sys/socket.h in a batch
D=/home/david/buster-fast-bench/5301-claude/deps
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
WF=$1
F=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
mapfile -t U < $D/musl.list
T=$C/libc/musl/src/network/if_freenameindex.c
W=/dev/shm/5368-bis; rm -rf $W; mkdir -p $W; cd $W
bad() { rm -f *.d; $WF -c -MD "${F[@]}" "$@" $T 2>/dev/null; grep -q sys/socket.h if_freenameindex.d; }
lo=0; hi=663
bad "${U[@]:0:664}" && echo "full prefix reproduces" || { echo "prefix does not reproduce"; exit; }
# find minimal end: smallest k so that U[k..663] reproduces? find single culprit by trying each unit alone
for i in $(seq 0 663); do if grep -q "net/if.h" ${U[$i]} 2>/dev/null; then bad "${U[$i]}" && echo "ALONE: ${U[$i]}"; fi; done
rm -rf $W
