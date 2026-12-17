# Sourced with $name set and $HOST_DIR set.
c=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
fixtures="$ROOT/corpora_local"
wdir=""
case "$name" in
    sqlite3|shell)
        args=("-I$c/sqlite" "$c/sqlite/$name.c")
        ;;
    sqlite3_nolib|shell_nolib)
        base="${name%_nolib}"
        args=(-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$c/sqlite" "$c/sqlite/$base.c")
        ;;
    radbin|lnk|raddbg)
        case "$name" in
            lnk) unit=linker/lnk ;;
            *) unit="$name/${name}_main" ;;
        esac
        wdir="$fixtures/rad/raddebugger/build"
        args=(-O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
              -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"'
              -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
              -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
              -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
              "../src/$unit.c")
        ;;
    lua33)
        args=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
        for f in "$fixtures/lua/lua-5.4.8/src/"*.c; do
            if [[ ${f##*/} != luac.c ]]; then args+=("$f"); fi
        done
        ;;
    musl1336)
        m=$c/libc/musl
        args=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$m/arch/x86_64" "-I$m/arch/generic"
              "-I$c/musl-generated/obj/src/internal" "-I$m/src/include" "-I$m/src/internal"
              "-I$c/musl-generated/obj/include" "-I$m/include")
        unset seen
        declare -A seen=()
        for f in "$m/src/"*/x86_64/*.c "$m/src/"*/*.c; do
            base=${f##*/}
            if [[ ! -v "seen[$base]" ]]; then
                args+=("$f")
                seen[$base]=1
            fi
        done
        ;;
    *) echo "Unknown workload: $name" >&2; exit 2 ;;
esac
