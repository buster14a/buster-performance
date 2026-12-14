#!/bin/bash
# build-rad.sh RAD COMPILER OUT: each RAD Debugger unit by the tape path, with build.sh's debug options less -g and the
# -W options (which the tape path refuses), linked as build.sh links it, into OUT.
# RAD: a raddebugger checkout at 5b0d5f67a46af5fffa52322e95a116dabf393103 whose build.sh has run once (metagen's
# generated files and build/blake3.a); COMPILER: buster's build/compiler.
set -u
R=$(cd "$1" && pwd); B=$(realpath "$2"); mkdir -p "$3"; O=$(cd "$3" && pwd)
cd "$R/build"
F=(-O0 -DBUILD_DEBUG=1 -mcx16 -I../src/ -I../local/ -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
   $(pkg-config --cflags freetype2))
GIT=(-DBUILD_GIT_HASH=\"$(git -C "$R" describe --always --dirty)\" -DBUILD_GIT_HASH_FULL=$(git -C "$R" rev-parse HEAD))
LINK="-lpthread -lm -lrt -ldl"
GFX="$(pkg-config --libs x11 xext xfixes xrandr gl egl freetype2)"
for u in raddbg/raddbg_main:raddbg radbin/radbin_main:radbin raddbg_server/raddbg_server_main:raddbg_server linker/lnk:radlink metagen/metagen_main:metagen; do
    src=${u%%:*}; out=${u##*:}
    rm -f "$O/$out.o"
    "$B" -c --tape -w "${GIT[@]}" "${F[@]}" ../src/$src.c -o "$O/$out.o" 2>/dev/null
    kind=$(readelf -p .comment "$O/$out.o" 2>/dev/null | grep -o 'buster[a-z -]*')
    extra=""; [ $out = raddbg ] && extra="$GFX"
    clang -Wl,--start-group "$O/$out.o" blake3.a -latomic -Wl,--end-group $LINK $extra -o "$O/$out" 2>"$O/$out.link.log"
    echo "$out: object by '$kind', link exit $?"
done
