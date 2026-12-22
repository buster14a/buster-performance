#!/bin/bash
# objcmp.sh: every corpus unit compiled with the merge base's, #5935's head's and this change's buster-wf-cc (S: a
# scratch directory with bin/main, bin/base, bin/head and inputs/ from tools/ci/fetch-wavefront.sh)
S=${S:?}; I=$S/inputs; C=$I/corpus; M=$C/libc/musl; G=$C/musl-generated/obj
RI="$(pkg-config --cflags freetype2) -isystem $(clang -print-resource-dir)/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include"
mkdir -p $I/raddebugger/build
one() # ARM
{
    B=$S/bin/$1; O=$S/oc/$1; mkdir -p $O; cd $O
    for u in sqlite3 shell; do $B -w -I$C/sqlite -c $C/sqlite/$u.c -o $O/sqlite_$u.o; done
    for f in $I/lua/src/*.c; do $B -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $f -o $O/lua_$(basename $f .c).o; done
    for f in $I/c-testsuite/tests/single-exec/*.c; do $B -w -c $f -o $O/ct_$(basename $f .c).o; done
    find $M/src $M/crt $M/ldso -name '*.c' 2>/dev/null | grep -v '/arm\|/aarch64\|/mips\|/powerpc\|/riscv\|/s390x\|/sh/\|/m68k\|/or1k\|/microblaze\|/i386\|/x32\|/loongarch' | sort | while read -r f; do
        $B -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$G/src/internal -I$M/src/include -I$M/src/internal -I$G/include -I$M/include -c $f -o $O/musl_$(echo ${f#$M/} | tr / _).o 2>/dev/null; done
    cd $I/raddebugger/build
    for u in $RAD; do $B -w -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $RI -c $u -o $O/rad_$(basename $u .c).o; done
}
RAD="$(cd $I/raddebugger/build; ls ../src/raddbg/raddbg_main.c ../src/radbin/radbin_main.c ../src/linker/lnk.c ../src/*/*_main.c 2>/dev/null | sort -u)"
for a in main base head; do one $a & done; wait
for a in main base; do for p in sqlite lua ct musl rad; do n=0; d=0
    for f in $S/oc/$a/${p}_*.o; do n=$((n+1)); cmp -s $f $S/oc/head/$(basename $f) || { d=$((d+1)); echo "  differs: $(basename $f)"; }; done
    echo "$a against head, $p: $n objects, $d differ; head has $(ls $S/oc/head/${p}_*.o | wc -l)"; done; done
