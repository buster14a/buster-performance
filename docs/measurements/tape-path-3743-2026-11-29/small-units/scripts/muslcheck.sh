#!/bin/bash
# muslcheck.sh [OBJECTS] [COMPILER]: musl's libc.a from a directory of the units' objects (default: the census's,
# /tmp/claude-0/small-musl), as the comparison's musl-link.sh makes it (musl's x86_64 .s files and crt by clang,
# mallocng by COMPILER --tape), its workload linked statically against it and run: the checksum must be the
# comparison's, 977155734192.
W=/home/user/work/small; O=${1:-/tmp/claude-0/small-musl}; B=${2:-/home/user/buster/build/compiler}
C=/home/user/corpus; MUSL=$C/libc/musl; MUSLGEN=$C/musl-generated; m=/tmp/claude-0/musl-rt
inc="-nostdinc -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include"
if [ ! -f $m/bench.o ]; then
  rm -rf $m && mkdir -p $m/asm && cd $MUSL
  for s in src/*/x86_64/*.s src/*/x86_64/*.S; do [ -f $s ] && clang -c $inc $s -o $m/asm/$(echo $s | tr / _).o; done
  clang -O2 -std=c99 -ffreestanding -D_XOPEN_SOURCE=700 $inc -c crt/crt1.c -o $m/crt1.o
  printf '.section .init\n.global _init\n_init:\n\tpush %%rax\n.section .fini\n.global _fini\n_fini:\n\tpush %%rax\n' > $m/crti.s
  printf '.section .init\n\tpop %%rax\n\tret\n.section .fini\n\tpop %%rax\n\tret\n' > $m/crtn.s
  clang -c $m/crti.s -o $m/crti.o; clang -c $m/crtn.s -o $m/crtn.o
  clang -O2 -nostdinc -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/include -I$MUSL/include -c $W/inputs/scripts/musl-bench.c -o $m/bench.o
  clang -c $W/inputs/scripts/musl-extra.s -o $m/asm/musl-extra.o
fi
cd $MUSL; list=$m/list && : > $list; : > $m/build.log
for f in $(cat $W/inputs/lists/musl.units); do
  dir=$(dirname $f); base=$(basename $f .c)
  case $dir in */x86_64) ;; *) if [ -f $dir/x86_64/$base.c ] || [ -f $dir/x86_64/$base.s ] || [ -f $dir/x86_64/$base.S ]; then continue; fi ;; esac
  obj=$O/$(echo $f | tr / _ | sed 's/\.c$/.o/')
  if [ -f $obj ]; then echo $obj >> $list; else echo "missing $f" >> $m/build.log; fi
done
rm -rf $m/ng && mkdir -p $m/ng
for f in $MUSL/src/malloc/mallocng/*.c; do (cd $m/ng && $B --tape -std=c99 -ffreestanding -D_XOPEN_SOURCE=700 $inc -c $f -o $(basename $f .c).o) >> $m/build.log 2>&1 || echo "mallocng FAILED $f" >> $m/build.log; done
ls $m/ng/*.o >> $list
echo "in libc.a: $(wc -l < $list) objects, written by: $(for f in $(cat $list); do readelf -p .comment $f 2>/dev/null | grep -o 'buster[a-z ]*' | head -1; done | sort | uniq -c | tr '\n' ' ')"
rm -f $m/libc.a && ar rcs $m/libc.a $(cat $list) $m/asm/*.o
clang -static -nostdlib -o $m/bench $m/crt1.o $m/crti.o $m/bench.o $m/libc.a $(clang -print-libgcc-file-name) $m/crtn.o >> $m/build.log 2>&1 || echo "link FAILED: $(tail -3 $m/build.log | cut -c1-300)"
echo "check: $(timeout 300 $m/bench 1 2>&1 | tail -1) (the comparison's: 977155734192); $(grep -c . $m/build.log) lines in the build log"
