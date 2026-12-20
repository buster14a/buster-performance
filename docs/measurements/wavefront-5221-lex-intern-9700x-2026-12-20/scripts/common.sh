#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C

export ROOT="$HOME/buster-fast-bench/5221-neon"
export CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
export CLANG_RES="$("$CLANG" -print-resource-dir)"
export CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
export LUA_DIR="$ROOT/corpora/lua-5.4.8/src"
export RAD_BUILD="$ROOT/corpora/raddebugger/build"
export DENSE_DIR="$ROOT/corpora/dense"
export OUT_TMP="$ROOT/tmp_out"

export EXCLUSIVE_OWNER="neon-5221-benchpress"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5221"

log_host_snap() {
    local tag="$1"
    local logf="$2"
    {
        echo "=== HOST_SNAP $tag $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
        echo "loadavg=$(cat /proc/loadavg)"
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
    } >> "$logf"
}

run_locked() {
    local title="$1"
    local to_sec="$2"
    local logf="$3"
    shift 3
    mkdir -p "$(dirname "$logf")"
    echo ">>> LOCK_START $(date -u +%Y-%m-%dT%H:%M:%SZ) title=$title" >> "$logf"
    EXCLUSIVE_OWNER="$EXCLUSIVE_OWNER" \
    EXCLUSIVE_TITLE="$title" \
    EXCLUSIVE_LINK="$EXCLUSIVE_LINK" \
    ~/buster-fast-bench/exclusive.sh timeout -k 5 "$to_sec" "$@" 2>> "$logf"
    echo "<<< LOCK_END $(date -u +%Y-%m-%dT%H:%M:%SZ) title=$title" >> "$logf"
}

setup_corpus_vars() {
    local c="$1"
    CORP_SINGLE=1
    CORP_CWD=""
    CORP_FLAGS=()
    CORP_FILES=()
    case "$c" in
        sqlite3|shell)
            CORP_CWD="$CORP/sqlite"
            CORP_FLAGS=(-c -w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
            CORP_FILES=("$CORP/sqlite/$c.c")
            ;;
        lua33)
            CORP_SINGLE=0
            CORP_CWD="$OUT_TMP/lua33"
            CORP_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
            for f in "$LUA_DIR"/*.c; do
                if [[ ${f##*/} != luac.c ]]; then
                    CORP_FILES+=("$f")
                fi
            done
            ;;
        musl1336)
            CORP_SINGLE=0
            CORP_CWD="$OUT_TMP/musl1336"
            local M="$CORP/libc/musl"
            declare -A seen=()
            for f in "$M/src/"*/x86_64/*.c "$M/src/"*/*.c; do
                local base=${f##*/}
                if [[ ! -v "seen[$base]" ]]; then
                    CORP_FILES+=("$f")
                    seen[$base]=1
                fi
            done
            CORP_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
                "-I$M/arch/x86_64" "-I$M/arch/generic" "-I$CORP/musl-generated/obj/src/internal"
                "-I$M/src/include" "-I$M/src/internal" "-I$CORP/musl-generated/obj/include" "-I$M/include"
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
            CORP_FLAGS=(-c -w -O0 -g -mcx16
                -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
                -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
                '-DBUILD_GIT_HASH="5b0d5f6"'
                -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
                -nostdinc -I../src -I../local
                -I/usr/include/freetype2 -I/usr/include/libpng16
                -isystem "$CLANG_RES/include" -isystem /usr/include)
            CORP_FILES=("../src/$unit.c")
            ;;
        dense_punct|mixed_density)
            CORP_CWD="$DENSE_DIR"
            CORP_FLAGS=(-c -w)
            CORP_FILES=("$DENSE_DIR/$c.c")
            ;;
        *)
            echo "Unknown corpus: $c" >&2
            return 2
            ;;
    esac
}
