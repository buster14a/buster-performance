#!/bin/bash
# One lock hold, untimed: compiler-comparison-2026-11-30's musl workload for each config: its libc.a from the census's
# objects (an arch .c over the generic .c of its name, musl's arch .s files assembled once by clang over the .c of
# theirs, as musl's Makefile picks), mallocng by the config, crt by clang, the workload linked statically; its checksum.
set -uo pipefail
. "$(dirname "$0")/common.sh"
inner()
{
    snapshot before
    m=$TS/musl-rt
    rm -rf "${m:?}" && mkdir -p $m/asm
    inc="-nostdinc -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include"
    cd $MUSL
    for s in src/*/x86_64/*.s src/*/x86_64/*.S; do [ -f $s ] && clang -c $inc $s -o $m/asm/$(echo $s | tr / _).o; done
    clang -O2 -std=c99 -ffreestanding -D_XOPEN_SOURCE=700 $inc -c crt/crt1.c -o $m/crt1.o
    printf '.section .init\n.global _init\n_init:\n\tpush %%rax\n.section .fini\n.global _fini\n_fini:\n\tpush %%rax\n' > $m/crti.s
    printf '.section .init\n\tpop %%rax\n\tret\n.section .fini\n\tpop %%rax\n\tret\n' > $m/crtn.s
    clang -c $m/crti.s -o $m/crti.o; clang -c $m/crtn.s -o $m/crtn.o
    clang -O2 -nostdinc -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/include -I$MUSL/include -c $W/scripts/musl-bench.c -o $m/bench.o
    : > $R/results/quality/musl-build.log
    clang -c $W/scripts/musl-extra.s -o $m/asm/musl-extra.o
    for c in $CONFIGS; do
        o=$TS/objects/musl/$c
        list=$m/$c.list && : > $list
        for f in $(cat $R/lists/musl.units); do
            dir=$(dirname $f); base=$(basename $f .c)
            case $dir in */x86_64) ;; *)
                if [ -f $dir/x86_64/$base.c ] || [ -f $dir/x86_64/$base.s ] || [ -f $dir/x86_64/$base.S ]; then continue; fi ;;
            esac
            obj=$o/$(echo $f | tr / _ | sed 's/\.c$/.o/')
            if [ -f $obj ]; then echo $obj >> $list; else echo "missing $c $f" >> $R/results/quality/musl-build.log; fi
        done
        mkdir -p $m/ng-$c
        for f in $MUSL/src/malloc/mallocng/*.c; do (cd $m/ng-$c && $(compiler_of $c) $(flags_of musl) -c $f -o $(basename $f .c).o) >> $R/results/quality/musl-build.log 2>&1 || echo "mallocng FAILED $c $f" >> $R/results/quality/musl-build.log; done
        ls $m/ng-$c/*.o >> $list
        ar rcs $m/libc-$c.a $(cat $list) $m/asm/*.o
        clang -static -nostdlib -o $m/bench-$c $m/crt1.o $m/crti.o $m/bench.o $m/libc-$c.a $(gcc -print-libgcc-file-name) $m/crtn.o >> $R/results/quality/musl-build.log 2>&1 || echo "link FAILED $c" >> $R/results/quality/musl-build.log
        echo "check $c $(timeout 120 $m/bench-$c 1 2>&1 | tail -1)" >> $R/results/quality/musl-build.log
    done
    snapshot after
}
export -f inner snapshot compiler_of flags_of
export W R T TS OPTION HEAD_COMMIT BASE_COMMIT SLICE MUSL MUSLGEN CONFIGS
mkdir -p $R/results/quality
$LOCK timeout -k 15 900 bash -c inner > $R/results/musl-link-hold.log 2>&1
