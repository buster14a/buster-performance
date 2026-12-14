#!/bin/bash
# objects.sh CONFIG...: one lock hold, untimed: each configuration's Lua (33 units, its --no-tape units by the full
# pipeline), speedtest1 (the unity file) and musl workload (every musl unit and mallocng by the configuration, an arch
# .c over the generic .c of its name, musl's arch .s by clang, crt by clang, the workload by clang -O2, linked
# statically), and their outputs: speedtest1's --verify hash, each Lua script's output's hash, the musl checksum.
set -uo pipefail
. "$(dirname "$0")/common.sh"
inner()
{
    snapshot before
    q=$W/results/quality
    mkdir -p $q $W/bin $W/musl
    m=$W/musl
    inc="-nostdinc -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include"
    if [ ! -f $m/bench.o ]; then
        mkdir -p $m/asm
        (cd $MUSL && for s in src/*/x86_64/*.s src/*/x86_64/*.S; do [ -f $s ] && clang -c $inc $s -o $m/asm/$(echo $s | tr / _).o; done)
        clang -c $O/scripts/musl-extra.s -o $m/asm/musl-extra.o
        clang -O2 -std=c99 -ffreestanding -D_XOPEN_SOURCE=700 $inc -c $MUSL/crt/crt1.c -o $m/crt1.o
        printf '.section .init\n.global _init\n_init:\n\tpush %%rax\n.section .fini\n.global _fini\n_fini:\n\tpush %%rax\n' > $m/crti.s
        printf '.section .init\n\tpop %%rax\n\tret\n.section .fini\n\tpop %%rax\n\tret\n' > $m/crtn.s
        clang -c $m/crti.s -o $m/crti.o; clang -c $m/crtn.s -o $m/crtn.o
        clang -O2 -nostdinc -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/include -I$MUSL/include -c $O/scripts/musl-bench.c -o $m/bench.o
    fi
    for c in $CONFIGS; do
        cc=$TREES/$(config_tree $c)/build/compiler
        full=",$(config_full $c),"
        log=$q/build.$c.log
        : > $log
        o=$W/objects/$c
        rm -rf "${o:?}" && mkdir -p $o/lua $o/musl $o/ng
        for u in $lua_units; do
            extra=; case $full in *",$u,"*) extra=--no-tape ;; esac
            $cc $extra $lua_flags -c $LUA/$u.c -o $o/lua/$u.o >> $log 2>&1 || echo "lua FAILED $u" >> $log
        done
        clang -o $W/bin/lua-$c $o/lua/*.o -lm -ldl >> $log 2>&1 || echo "lua link FAILED" >> $log
        $cc $sqlite_flags -c $O/inputs/speedtest1-unity.c -o $o/speedtest1.o >> $log 2>&1 || echo "speedtest1 FAILED" >> $log
        clang -o $W/bin/speedtest1-$c $o/speedtest1.o -lm >> $log 2>&1 || echo "speedtest1 link FAILED" >> $log
        list=$o/musl.list && : > $list
        while read -r f; do
            dir=$(dirname $f); base=$(basename $f .c)
            case $dir in */x86_64) ;; *)
                if [ -f $MUSL/$dir/x86_64/$base.c ] || [ -f $MUSL/$dir/x86_64/$base.s ] || [ -f $MUSL/$dir/x86_64/$base.S ]; then continue; fi ;;
            esac
            obj=$o/musl/$(echo $f | tr / _ | sed 's/\.c$/.o/')
            (cd $o/musl && $cc $musl_flags -c $MUSL/$f -o $obj) >> $log 2>&1 && echo $obj >> $list || echo "musl FAILED $f" >> $log
        done < $O/lists/musl.units
        for f in $MUSL/src/malloc/mallocng/*.c; do $cc $musl_flags -c $f -o $o/ng/$(basename $f .c).o >> $log 2>&1 || echo "mallocng FAILED $f" >> $log; done
        ls $o/ng/*.o >> $list
        rm -f $m/libc-$c.a
        ar rcs $m/libc-$c.a $(cat $list) $m/asm/*.o
        clang -static -nostdlib -o $W/bin/bench-$c $m/crt1.o $m/crti.o $m/bench.o $m/libc-$c.a $(gcc -print-libgcc-file-name) $m/crtn.o >> $log 2>&1 || echo "musl link FAILED" >> $log
        check=$q/check.$c.log
        : > $check
        rm -rf "${W:?}/st" && mkdir -p $W/st/tmp
        h=$(cd $W/st && TMPDIR=$W/st/tmp SQLITE_TMPDIR=$W/st/tmp timeout 120 $W/bin/speedtest1-$c --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify $W/st/db 2>&1 | grep -i 'verification hash')
        echo "speedtest1 $h" >> $check
        for s in arithmetic calls closures strings tables; do
            echo "lua $s $(cd $O/scripts && timeout 120 $W/bin/lua-$c lua/$s.lua 2>&1 | sha256sum | cut -c1-16)" >> $check
        done
        echo "musl $(timeout 120 $W/bin/bench-$c 1 2>&1 | tail -1)" >> $check
    done
    snapshot after
}
export -f inner snapshot config_tree config_full
export W TREES O SQLITE MUSL MUSLGEN LUA CONFIGS lua_flags sqlite_flags musl_flags lua_units
CONFIGS="$*"
$LOCK timeout -k 15 1200 bash -c inner > $W/results/objects-hold.log 2>&1
for c in $CONFIGS; do echo "== $c"; grep -c FAILED $W/results/quality/build.$c.log; cat $W/results/quality/check.$c.log; done
