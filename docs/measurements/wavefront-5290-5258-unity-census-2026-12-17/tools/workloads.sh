# Sourced with $name and $HOST_DIR set.
c=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
fixtures="$ROOT/corpora"
wdir=""
case "$name" in
    sqlite3)
        wdir="$c/sqlite"
        args=("-I$c/sqlite" "$c/sqlite/sqlite3.c")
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
    *) echo "Unknown workload: $name" >&2; exit 2 ;;
esac
