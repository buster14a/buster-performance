#!/usr/bin/env bash
# Kernel cycles of a small unit by entry point (call graphs, the compiler's processes alone), at main.
cd ~/buster-fast-bench/tape-claude-ky3spc
export EXCLUSIVE_OWNER=claude-tape-ky3spc EXCLUSIVE_TITLE="tape path compile speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
W=$PWD
C=$W/main/build/compiler
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
mkdir -p prof6
musl=(--tape -c --predefines provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I libc/musl/arch/x86_64 -I libc/musl/arch/generic -I musl-generated/obj/src/internal -I libc/musl/src/include -I libc/musl/src/internal -I musl-generated/obj/include -I libc/musl/include)
{
uname -r
cat /sys/kernel/mm/transparent_hugepage/enabled /sys/kernel/mm/transparent_hugepage/defrag
cd $CORP
for u in empty printf; do
  if [ $u = empty ]; then src=$W/prof1/empty.c; else src=libc/musl/src/stdio/printf.c; fi
  ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:k -c 20011 -g -o /dev/shm/tcky-k.data -- bash -c 'for i in $(seq 400); do "$@" -o /dev/shm/tcky.o; done' _ $C "${musl[@]}" $src
  perf report -i /dev/shm/tcky-k.data --comm compiler --children --sort symbol --stdio -g none 2>/dev/null | grep -v '^#' | grep -v '^$' | head -150 > $W/prof6/$u-children.txt
  perf report -i /dev/shm/tcky-k.data --comm compiler --no-children --sort symbol --stdio -g none 2>/dev/null | grep -v '^#' | grep -v '^$' | head -60 > $W/prof6/$u-self.txt
  perf report -i /dev/shm/tcky-k.data --sort comm --stdio -g none 2>/dev/null | grep -v '^#' | grep -v '^$' | head -5 > $W/prof6/$u-comm.txt
  ~/buster-fast-bench/exclusive.sh taskset -c 2 perf trace -s -o $W/prof6/$u-trace.txt -- $C "${musl[@]}" $src -o /dev/shm/tcky.o
done
rm -f /dev/shm/tcky-k.data /dev/shm/tcky.o
echo done
} > $W/prof6.log 2>&1
