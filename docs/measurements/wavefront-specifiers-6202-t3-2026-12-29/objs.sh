#!/bin/bash
# objs.sh COMPILER OUT [args...]: a line "name md5" or "name refused" for each unit of the corpora and fixtures
B=$1; O=$2; shift 2; X="$*"; I=/tmp/wf-inputs; T=$(mktemp -d); export B X I T
one() { n=$1; shift; o=$T/$n.o; if "$B" $X -w -c "$@" -o $o 2>$T/$n.err; then echo "$n $(md5sum < $o | cut -c1-32)"; else echo "$n refused $? $(head -1 $T/$n.err | tr -d '\n' | tail -c 120)"; fi; rm -f $o $T/$n.err; }
export -f one
{
for f in sqlite3 shell; do echo "one $f -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$I/corpus/sqlite $(find $I/corpus/sqlite -name $f.c | head -1)"; done
for f in $I/lua/src/*.c; do echo "one lua-$(basename $f) -DLUA_USE_POSIX $f"; done
M=$I/corpus/libc/musl; G=$I/corpus/musl-generated/obj
for f in $(cd $M && find src -name '*.c' | sort); do echo "one musl-$(echo $f|tr / _) -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$G/src/internal -I$M/src/include -I$M/src/internal -I$G/include -I$M/include $M/$f"; done
for f in $I/c-testsuite/tests/single-exec/*.c; do echo "one ct-$(basename $f) $f"; done
for d in zlib libpng pcre2/src; do for f in $I/$d/*.c; do echo "one lib-$(echo $d|tr / _)-$(basename $f) -DHAVE_CONFIG_H -I$I/zlib -I$I/$d $f"; done; done
R=$I/raddebugger; for f in raddbg/raddbg_main radbin/radbin_main linker/lnk; do echo "cd $R/src 2>/dev/null && one rad-$(basename $f) -I$R/src -I$R/local -DBUILD_DEBUG=1 -D_GNU_SOURCE -DLNX_WM_ICON=1 -I/usr/include/freetype2 -I/usr/include/libpng16 $R/src/$f.c"; done
for f in $(find /home/user/buster/src/samples/compiler -name '*.c'); do echo "one fx-$(echo ${f#/home/user/buster/src/samples/compiler/}|tr / _) -I/home/user/buster/src/samples/compiler/include $f"; done
for f in /tmp/claude-0/s/522447202071/scratchpad/hdr/*.c; do echo "one hdr-$(basename $f) -D_GNU_SOURCE $f"; done
for f in cc opt; do echo "one self-$f -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5 -I/home/user/buster/src /home/user/buster/src/buster/app/$f.c"; done
} | xargs -P4 -d '\n' -n1 bash -c 'eval "$0"' | sort > $O
rm -rf $T; wc -l < $O; grep -c refused $O
