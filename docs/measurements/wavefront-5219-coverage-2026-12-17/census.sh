#!/usr/bin/env bash
# Run from the directory with the two binaries. Each invocation gets its own lock.
set -euo pipefail
export LC_ALL=C
root=$PWD
host=$HOME/buster-fast-bench
c=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
fixtures=$host/wf-ceiling-agy/corpora
name=$1
case "$name" in
    sqlite3|shell) args=("-I$c/sqlite" "$c/sqlite/$name.c") ;;
    radbin|lnk|raddbg)
        case "$name" in
           lnk) unit=linker/lnk ;;
           *) unit="$name/${name}_main" ;;
        esac
        args=(-O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
              -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"'
              -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
              -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
              -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
              "../src/$unit.c")
        ;;
    lua33)
        args=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX --preamble-stats)
        for f in "$fixtures/lua/lua-5.4.8/src/"*.c; do
            if [[ ${f##*/} != luac.c ]]; then args+=("$f"); fi
        done
        ;;
    musl1336)
        m=$c/libc/musl
        args=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$m/arch/x86_64" "-I$m/arch/generic"
              "-I$c/musl-generated/obj/src/internal" "-I$m/src/include" "-I$m/src/internal"
              "-I$c/musl-generated/obj/include" "-I$m/include" --preamble-stats)
        declare -A seen=()
        for f in "$m/src/"*/x86_64/*.c "$m/src/"*/*.c; do
            base=${f##*/}
            if [[ ! -v "seen[$base]" ]]; then
                args+=("$f")
                seen[$base]=1
            fi
        done
        ;;
    *) exit 2 ;;
esac
for variant in control counts; do
    out=$root/out-$name-$variant
    mkdir -p "$out"
    cd "$out"
    extra=()
    case "$name" in
        radbin|lnk|raddbg) cd "$fixtures/rad/raddebugger/build"; extra=(-o "$out/$name.o") ;;
    esac
    "$host/exclusive.sh" timeout 30 taskset -c 2 "$root/$variant" -c -w "${args[@]}" "${extra[@]}"
    cd "$root"
done
diff -qr "out-$name-control" "out-$name-counts"
printf '%s identical objects=' "$name"
find "out-$name-counts" -name '*.o' | wc -l
