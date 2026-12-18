#!/usr/bin/env bash
set -euo pipefail

export ROOT="$HOME/buster-fast-bench/census-5490-lex-directives"
export CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
export CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
export RAD_BUILD="$ROOT/corpora/rad/raddebugger/build"
export SHM_ROOT="/dev/shm/census-5490-lex-directives"

export EXCLUSIVE_OWNER="agy-5490-census"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5490"

run_locked() {
    local title="$1"
    local to_sec="$2"
    shift 2
    EXCLUSIVE_OWNER="$EXCLUSIVE_OWNER" \
    EXCLUSIVE_TITLE="$title" \
    EXCLUSIVE_LINK="$EXCLUSIVE_LINK" \
    ~/buster-fast-bench/exclusive.sh timeout -k 5 "$to_sec" "$@"
}

setup_corpus_vars() {
    local c="$1"
    CORP_SINGLE=1
    CORP_CWD=""
    CORP_BYTES=0
    CORP_FLAGS=()
    CORP_FILES=()
    case "$c" in
        sqlite3)
            CORP_CWD="$CORP/sqlite"
            CORP_BYTES=$(stat -c%s "$CORP/sqlite/sqlite3.c")
            CORP_FLAGS=(-c -w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
            CORP_FILES=("$CORP/sqlite/sqlite3.c")
            ;;
        shell)
            CORP_CWD="$CORP/sqlite"
            CORP_BYTES=$(stat -c%s "$CORP/sqlite/shell.c")
            CORP_FLAGS=(-c -w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
            CORP_FILES=("$CORP/sqlite/shell.c")
            ;;
        lua)
            CORP_SINGLE=0
            CORP_CWD="$SHM_ROOT/out/lua"
            mapfile -t CORP_FILES < "$ROOT/corpora/lua33.list"
            CORP_BYTES=$(stat -c%s "${CORP_FILES[@]}" | awk '{s+=$1} END{print s}')
            CORP_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
            ;;
        musl)
            CORP_SINGLE=0
            CORP_CWD="$SHM_ROOT/out/musl"
            mapfile -t CORP_FILES < "$ROOT/corpora/musl1336.list"
            CORP_BYTES=$(stat -c%s "${CORP_FILES[@]}" | awk '{s+=$1} END{print s}')
            CORP_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
                "-I$CORP/libc/musl/arch/x86_64"
                "-I$CORP/libc/musl/arch/generic"
                "-I$CORP/musl-generated/obj/src/internal"
                "-I$CORP/libc/musl/src/include"
                "-I$CORP/libc/musl/src/internal"
                "-I$CORP/musl-generated/obj/include"
                "-I$CORP/libc/musl/include"
                -c)
            ;;
        radbin|lnk|raddbg)
            local unit=""
            case "$c" in
                radbin) unit="radbin/radbin_main" ;;
                lnk)    unit="linker/lnk" ;;
                raddbg) unit="raddbg/raddbg_main" ;;
            esac
            CORP_CWD="$RAD_BUILD"
            CORP_BYTES=$(stat -c%s "$RAD_BUILD/../src/$unit.c")
            CORP_FLAGS=(-c -w -O0 -g -mcx16
                -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
                -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
                '-DBUILD_GIT_HASH="5b0d5f6"'
                -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
                -nostdinc -I../src -I../local
                -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
                -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
            CORP_FILES=("../src/$unit.c")
            ;;
        *)
            echo "Unknown corpus: $c" >&2
            return 2
            ;;
    esac
}
