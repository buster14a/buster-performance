#!/usr/bin/env bash
# Kernel and user cycles by symbol for an empty unit and musl's printf.c, 400 compiles each; faults of printf.c by region.
cd ~/buster-fast-bench/tape-claude-ky3spc
export EXCLUSIVE_OWNER=claude-tape-ky3spc EXCLUSIVE_TITLE="tape path compile speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
W=$PWD
C=$W/main/build/compiler
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
mkdir -p prof3
musl=(--tape -c --predefines provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I libc/musl/arch/x86_64 -I libc/musl/arch/generic -I musl-generated/obj/src/internal -I libc/musl/src/include -I libc/musl/src/internal -I musl-generated/obj/include -I libc/musl/include)
{
cd $CORP
for f in empty printf; do
  [ $f = empty ] && src=$W/prof1/empty.c || src=libc/musl/src/stdio/printf.c
  ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e page-faults -c 1 -d -o /dev/shm/tcky-f.data -- $C "${musl[@]}" $src -o /dev/shm/tcky.o
  perf script -i /dev/shm/tcky-f.data -F ip,sym,addr 2>/dev/null > $W/prof3/faults-$f.txt
  echo "-- $f: $(wc -l < $W/prof3/faults-$f.txt) faults"
  awk '{a=strtonum("0x"$1); r="mmap"; if (a < 0xe66000) r="rodata"; else if (a < 0x2a00000) r="baked"; else if (a < 0x5581000) r="text"; else if (a < 0x598b000) r="relro"; else if (a < 0x131a6000) r="data/bss"; else if (a < 0x600000000000) r="brk"; else if (a >= 0x7ff000000000) r="stack"; c[r]++} END {for (k in c) printf "   %-12s %d\n", k, c[k]}' $W/prof3/faults-$f.txt
  ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:k -c 20011 -g -o /dev/shm/tcky-k.data -- bash -c 'for i in $(seq 400); do "$@" -o /dev/shm/tcky.o; done' _ $C "${musl[@]}" $src
  perf report -i /dev/shm/tcky-k.data --comm compiler --no-children --sort symbol --stdio -g none 2>/dev/null | grep -v '^#' | grep -v '^$' | head -50 > $W/prof3/kernel-self-$f.txt
  perf report -i /dev/shm/tcky-k.data --comm compiler --children --sort symbol --stdio -g none 2>/dev/null | grep -v '^#' | grep -v '^$' | head -80 > $W/prof3/kernel-children-$f.txt
  perf report -i /dev/shm/tcky-k.data --sort comm --stdio -g none 2>/dev/null | grep -v '^#' | grep -v '^$' | head -10 > $W/prof3/kernel-comm-$f.txt
  ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:u -c 20011 -o /dev/shm/tcky-u.data -- bash -c 'for i in $(seq 400); do "$@" -o /dev/shm/tcky.o; done' _ $C "${musl[@]}" $src
  perf report -i /dev/shm/tcky-u.data --comm compiler --no-children --sort symbol --stdio 2>/dev/null | grep -v '^#' | grep -v '^$' | head -70 > $W/prof3/user-self-$f.txt
done
rm -f /dev/shm/tcky-f.data /dev/shm/tcky-k.data /dev/shm/tcky-u.data /dev/shm/tcky.o
echo done
} > $W/prof3.log 2>&1
