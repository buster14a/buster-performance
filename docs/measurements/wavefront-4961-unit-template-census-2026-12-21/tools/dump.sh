#!/bin/sh
# Dumps every corpus with the census driver and checks each object against the stock driver's.
# Usage: dump.sh SCRATCH   (SCRATCH holds bin/buster-wf-cc, bin/buster-wf-ud2 and inputs/ from tools/ci/fetch-wavefront.sh)
S=$1
mkdir -p "$S/out2/lua" && rm -f "$S"/out2/*.ud
one() { # name, directory, arguments...
    name=$1; dir=$2; shift 2
    (cd "$dir" && "$S/bin/buster-wf-cc" "$@" -o "$S/out2/$name.o" && WF_UD_OUT="$S/out2/$name.ud" "$S/bin/buster-wf-ud2" "$@" -o "$S/out2/$name.ud.o") 2>> "$S/out2/log.txt"
    cmp -s "$S/out2/$name.o" "$S/out2/$name.ud.o" && echo "$name identical $(sha256sum < "$S/out2/$name.o" | cut -c1-64)" || echo "$name DIFFERS"
}
one sqlite3 "$S" -c inputs/corpus/sqlite/sqlite3.c
one shell "$S" -c inputs/corpus/sqlite/shell.c
RD=$(clang -print-resource-dir)
for u in raddbg/raddbg_main linker/lnk radbin/radbin_main; do
    one "$(basename $u)" "$S/inputs/raddebugger/build" -c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf \
        -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local \
        -I/usr/include/freetype2 -I/usr/include/libpng16 -isystem "$RD/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include "../src/$u.c"
done
same=0; n=0
for f in "$S"/inputs/lua/src/*.c; do
    b=$(basename "$f" .c); n=$((n + 1))
    "$S/bin/buster-wf-cc" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$f" -o "$S/out2/lua/$b.o" 2>> "$S/out2/log.txt"
    WF_UD_OUT="$S/out2/lua.ud" "$S/bin/buster-wf-ud2" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$f" -o "$S/out2/lua/$b.ud.o" 2>> "$S/out2/log.txt"
    cmp -s "$S/out2/lua/$b.o" "$S/out2/lua/$b.ud.o" && same=$((same + 1))
done
echo "lua $same of $n identical"
