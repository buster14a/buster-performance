#!/usr/bin/env bash
# Defines corpus_args NAME OUTDIR -> sets C_KIND ("single"|"batch"), C_OUT (single .o path or dir), C_ARGS array
mapfile -t LUA_FILES < "$LUA_LIST"
mapfile -t MUSL_FILES < "$MUSL_LIST"

RADF=(
    -c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
    '-DBUILD_GIT_HASH="5b0d5f6"'
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
    -nostdinc -I"$RAD/src" -I"$RAD/local"
    -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16"
    -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system"
)
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSLF=(
    -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
    -I"$CORP/libc/musl/arch/x86_64"
    -I"$CORP/libc/musl/arch/generic"
    -I"$CORP/musl-generated/obj/src/internal"
    -I"$CORP/libc/musl/src/include"
    -I"$CORP/libc/musl/src/internal"
    -I"$CORP/musl-generated/obj/include"
    -I"$CORP/libc/musl/include"
    -c
)

ALL_CORPORA=(stdio_med sqlite shell lua musl radbin lnk raddbg)

corpus_setup() {
    local name="$1"
    local outdir="$2"
    mkdir -p "$outdir"
    case "$name" in
        stdio_med)
            C_KIND=single; C_OUT="$outdir/o.o"
            C_ARGS=(-O0 -c "$HELLO_C" -o "$C_OUT")
            ;;
        sqlite)
            C_KIND=single; C_OUT="$outdir/o.o"
            C_ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$C_OUT")
            ;;
        shell)
            C_KIND=single; C_OUT="$outdir/o.o"
            C_ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$C_OUT")
            ;;
        raddbg)
            C_KIND=single; C_OUT="$outdir/o.o"
            C_ARGS=("${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$C_OUT")
            ;;
        radbin)
            C_KIND=single; C_OUT="$outdir/o.o"
            C_ARGS=("${RADF[@]}" "$RAD/src/radbin/radbin_main.c" -o "$C_OUT")
            ;;
        lnk)
            C_KIND=single; C_OUT="$outdir/o.o"
            C_ARGS=("${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$C_OUT")
            ;;
        lua)
            C_KIND=batch; C_OUT="$outdir"
            C_ARGS=("${LUAF[@]}" "${LUA_FILES[@]}")
            ;;
        musl)
            C_KIND=batch; C_OUT="$outdir"
            C_ARGS=("${MUSLF[@]}" "${MUSL_FILES[@]}")
            ;;
        *)
            echo "Unknown corpus: $name" >&2; return 1 ;;
    esac
}
