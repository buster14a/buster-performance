#!/bin/bash
# musl-g1.sh: which of musl's units' objects differ between main's build and the branch's, and whether the musl
# workload (compiler-comparison-2026-11-30's musl-bench.c, linked statically as its musl-link.sh does) holds them.
set -uo pipefail
S=/tmp/claude-0/s/166519488038/scratchpad
OUT=$S/musl-g1; rm -rf $OUT; mkdir -p $OUT/main $OUT/head $OUT/rt/asm
MUSL=/home/user/corpus/libc/musl; MUSLGEN=/home/user/corpus/musl-generated
FLAGS="-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include"
D=/home/user/buster-performance/docs/measurements/compiler-comparison-2026-11-30
cp $D/9700x/lists/musl.units $OUT/musl.units
cd $MUSL
for side in main head; do
  C=$S/gates-$side/compiler; [ $side = head ] && C=$S/gates-head3/compiler
  export C FLAGS OUT side
  cat $OUT/musl.units | xargs -P4 -I{} sh -c 'o=$OUT/$side/$(echo {} | tr / _ | sed "s/\.c\$/.o/"); $C $FLAGS -c {} -o $o 2>/dev/null || echo "failed {}"' > $OUT/compile-$side.log
  mkdir -p $OUT/$side/ng
  for f in src/malloc/mallocng/*.c; do $C $FLAGS -c $f -o $OUT/$side/ng/$(basename $f .c).o 2>>$OUT/compile-$side.log; done
done
: > $OUT/differ.txt
while read -r u; do o=$(echo $u | tr / _ | sed 's/\.c$/.o/'); cmp -s $OUT/main/$o $OUT/head/$o || echo "$u" >> $OUT/differ.txt; done < $OUT/musl.units
for f in $OUT/main/ng/*.o; do cmp -s $f $OUT/head/ng/$(basename $f) || echo "mallocng $(basename $f)" >> $OUT/differ.txt; done
m=$OUT/rt
inc="-nostdinc -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include"
for s in src/*/x86_64/*.s src/*/x86_64/*.S; do [ -f $s ] && clang -c $inc $s -o $m/asm/$(echo $s | tr / _).o; done
clang -O2 -std=c99 -ffreestanding -D_XOPEN_SOURCE=700 $inc -c crt/crt1.c -o $m/crt1.o
printf '.section .init\n.global _init\n_init:\n\tpush %%rax\n.section .fini\n.global _fini\n_fini:\n\tpush %%rax\n' > $m/crti.s
printf '.section .init\n\tpop %%rax\n\tret\n.section .fini\n\tpop %%rax\n\tret\n' > $m/crtn.s
clang -c $m/crti.s -o $m/crti.o; clang -c $m/crtn.s -o $m/crtn.o
clang -O2 -nostdinc -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/include -I$MUSL/include -c $D/scripts/musl-bench.c -o $m/bench.o
clang -c $D/scripts/musl-extra.s -o $m/asm/musl-extra.o
for side in main head; do
  list=$m/$side.list; : > $list
  while read -r f; do
    dir=$(dirname $f); base=$(basename $f .c)
    case $dir in */x86_64) ;; *) if [ -f $dir/x86_64/$base.c ] || [ -f $dir/x86_64/$base.s ] || [ -f $dir/x86_64/$base.S ]; then continue; fi ;; esac
    echo $OUT/$side/$(echo $f | tr / _ | sed 's/\.c$/.o/') >> $list
  done < $OUT/musl.units
  ls $OUT/$side/ng/*.o >> $list
  rm -f $m/libc-$side.a; ar rcs $m/libc-$side.a $(cat $list) $m/asm/*.o
  clang -static -nostdlib -Wl,-Map=$m/bench-$side.map -o $m/bench-$side $m/crt1.o $m/crti.o $m/bench.o $m/libc-$side.a $(gcc -print-libgcc-file-name) $m/crtn.o > $m/link-$side.log 2>&1 || echo "link failed $side" >> $m/link-$side.log
  echo "$side checksum $(timeout 120 $m/bench-$side 1 2>&1 | tail -1)" >> $OUT/summary.txt
done
sha256sum $m/bench-main $m/bench-head >> $OUT/summary.txt
cmp -s $m/bench-main $m/bench-head && echo "the two workloads are the same bytes" >> $OUT/summary.txt
for u in $(cat $OUT/differ.txt | grep -v mallocng); do o=$(echo $u | tr / _ | sed 's/\.c$/.o/'); echo "$u in the head's map: $(grep -c "($o)" $m/bench-head.map)" >> $OUT/summary.txt; done
echo done >> $OUT/summary.txt
