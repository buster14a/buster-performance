#!/bin/bash
# Two objects edited at once through buster-ld's daemon, each edit moving a function inside its section at an equal
# section size, against a fresh link (buster#5846). usage: daemon-two.sh BUSTER_LD WORKDIR
L=$1; W=$2; mkdir -p $W; cd $W
unit() { # NAME FIRST_NOPS SECOND_NOPS
cat <<X
    .text
    .p2align 4
    .globl $1_one
    .type $1_one,@function
$1_one:
    .cfi_startproc
    .fill $2, 1, 0x90
    movl \$1, %eax
    ret
    .cfi_endproc
    .size $1_one, .-$1_one
    .globl $1_two
    .type $1_two,@function
$1_two:
    .cfi_startproc
    .fill $3, 1, 0x90
    movl \$2, %eax
    ret
    .cfi_endproc
    .size $1_two, .-$1_two
    .section .note.GNU-stack,"",@progbits
X
}
echo 'int a_one(void); int a_two(void); int b_one(void); int b_two(void); int main(void){ return a_one() + a_two() + b_one() + b_two() - 6; }' > m.c
clang -O1 -fPIE -c m.c -o m.o
for v in 1 2; do for n in a b; do if [ $v = 1 ]; then unit $n 16 48; else unit $n 32 32; fi > $n$v.s; clang -c $n$v.s -o $n$v.o; done; done
export BUSTER_LD_SOCKET=$W/s.sock
$L --daemon > daemon.log 2>&1 & pid=$!
for i in 1 2 3 4 5 6 7 8 9 10; do [ -S $BUSTER_LD_SOCKET ] && break; sleep 0.1; done
line() { echo -pie --eh-frame-hdr --build-id --incremental -dynamic-linker /lib64/ld-linux-x86-64.so.2 /usr/lib/x86_64-linux-gnu/Scrt1.o a.o b.o m.o -L/usr/lib/x86_64-linux-gnu -lc -o $1; }
which=${3:-both}
cp a1.o a.o; cp b1.o b.o; $L $(line out) ; echo "seed $?"
sleep 0.05
if [ $which = both ] || [ $which = a ]; then cat a2.o > a.o; fi
if [ $which = both ] || [ $which = b ]; then cat b2.o > b.o; fi
$L $(line out); echo "edit $?"
env -u BUSTER_LD_SOCKET $L $(line fresh); echo "fresh $?"
cmp out fresh && echo "SAME as a fresh link"; cmp -l out fresh | wc -l
./out; echo "runs: $?"
readelf --debug-dump=frames-interp out > /dev/null 2>&1
for f in out fresh; do echo "$f .eh_frame_hdr:"; readelf -x .eh_frame_hdr $f | grep 0x | cut -c1-50; done
$L --stop; wait $pid
