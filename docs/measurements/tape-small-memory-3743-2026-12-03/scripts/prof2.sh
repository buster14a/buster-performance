#!/usr/bin/env bash
# Where a small unit's fixed cost goes: wall time from the parent's side, page faults by address, kernel cycles by symbol.
cd ~/buster-fast-bench/tape-claude-ky3spc
export EXCLUSIVE_OWNER=claude-tape-ky3spc EXCLUSIVE_TITLE="tape path compile speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
W=$PWD
C=$W/main/build/compiler
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
mkdir -p prof2
clang -O2 -o $W/spawn $W/spawn.c
musl=(--tape -c --predefines provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I libc/musl/arch/x86_64 -I libc/musl/arch/generic -I musl-generated/obj/src/internal -I libc/musl/src/include -I libc/musl/src/internal -I musl-generated/obj/include -I libc/musl/include)
{
cd $CORP
echo "== wall from the parent (spawn, 400 runs each)"
for f in nothing empty memcpy printf; do
  case $f in
    nothing) cmd=($W/prof1/nothing) ;;
    empty) cmd=($C "${musl[@]}" $W/prof1/empty.c -o /dev/shm/tcky.o) ;;
    *) cmd=($C "${musl[@]}" libc/musl/src/$( [ $f = memcpy ] && echo string || echo stdio )/$f.c -o /dev/shm/tcky.o) ;;
  esac
  printf '%-10s %s\n' $f "$(~/buster-fast-bench/exclusive.sh taskset -c 2 $W/spawn 400 "${cmd[@]}")"
done
echo "== faults by address region"
for f in empty memcpy; do
  [ $f = empty ] && src=$W/prof1/empty.c || src=libc/musl/src/string/memcpy.c
  ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e page-faults -c 1 -d -o /dev/shm/tcky-f.data -- $C "${musl[@]}" $src -o /dev/shm/tcky.o
  perf script -i /dev/shm/tcky-f.data -F ip,sym,addr 2>/dev/null > $W/prof2/faults-$f.txt
  echo "-- $f: $(wc -l < $W/prof2/faults-$f.txt) faults"
  awk '{a=strtonum("0x"$1); r="mmap"; if (a < 0xe66000) r="rodata"; else if (a < 0x2a00000) r="baked"; else if (a < 0x5581000) r="text"; else if (a < 0x598b000) r="relro"; else if (a < 0x131a6000) r="data/bss"; else if (a < 0x600000000000) r="brk"; else if (a >= 0x7ff000000000) r="stack"; c[r]++} END {for (k in c) printf "   %-12s %d\n", k, c[k]}' $W/prof2/faults-$f.txt
  awk '{print $2}' $W/prof2/faults-$f.txt | sort | uniq -c | sort -rn | head -25 > $W/prof2/faults-$f-bysym.txt
done
rm -f /dev/shm/tcky-f.data
echo "== kernel cycles by symbol, 300 compiles of memcpy.c"
~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:k -c 20011 -g -o /dev/shm/tcky-k.data -- bash -c 'for i in $(seq 300); do "$@" -o /dev/shm/tcky.o; done' _ $C "${musl[@]}" libc/musl/src/string/memcpy.c
perf report -i /dev/shm/tcky-k.data --comm compiler --no-children --sort symbol --stdio -g none 2>/dev/null | grep -v '^#' | grep -v '^$' | head -45 > $W/prof2/kernel-self.txt
perf report -i /dev/shm/tcky-k.data --comm compiler --children --sort symbol --stdio -g none 2>/dev/null | grep -v '^#' | grep -v '^$' | head -70 > $W/prof2/kernel-children.txt
rm -f /dev/shm/tcky-k.data
echo "== user cycles by symbol, 300 compiles of memcpy.c"
~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:u -c 20011 -o /dev/shm/tcky-u.data -- bash -c 'for i in $(seq 300); do "$@" -o /dev/shm/tcky.o; done' _ $C "${musl[@]}" libc/musl/src/string/memcpy.c
perf report -i /dev/shm/tcky-u.data --comm compiler --no-children --sort symbol --stdio 2>/dev/null | grep -v '^#' | grep -v '^$' | head -60 > $W/prof2/user-self.txt
rm -f /dev/shm/tcky-u.data /dev/shm/tcky.o
echo done
} > $W/prof2.log 2>&1
