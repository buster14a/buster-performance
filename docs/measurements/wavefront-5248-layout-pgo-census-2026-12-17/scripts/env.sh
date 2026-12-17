#!/usr/bin/env bash
export WORK="$HOME/buster-fast-bench/census-5248-layout-pgo"
export SRC="$WORK/src"
export BIN="$WORK/bin"
export RAW="$WORK/raw"
export CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
export LLD="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/ld.lld"
export LLVM_PROFDATA="/usr/bin/llvm-profdata"
export CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
export RAD="$WORK/corpora/rad/raddebugger"
export HDR="$WORK/corpora/rad/headers"
export LUA_LIST="$WORK/corpora/lua33.list"
export MUSL_LIST="$WORK/corpora/musl1336.list"
export HELLO_C="$WORK/corpora/hello.c"

export EXCLUSIVE_OWNER="agy-5248"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5248"

run_locked() {
    local title="$1"
    local log="$2"
    shift 2
    mkdir -p "$(dirname "$log")"
    EXCLUSIVE_OWNER="$EXCLUSIVE_OWNER" \
    EXCLUSIVE_TITLE="$title" \
    EXCLUSIVE_LINK="$EXCLUSIVE_LINK" \
    "$HOME/buster-fast-bench/exclusive.sh" \
    bash -c '
        log="$1"; shift
        {
            echo "=== START $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
            echo "CMD: $*"
            echo "LOAD_BEFORE: $(cat /proc/loadavg)"
            echo "PS_BEFORE:"
            ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
        } >> "$log"
        rc=0
        "$@" || rc=$?
        {
            echo "RC: $rc"
            echo "LOAD_AFTER: $(cat /proc/loadavg)"
            echo "PS_AFTER:"
            ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
            echo "=== END $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
        } >> "$log"
        exit "$rc"
    ' _ "$log" "$@"
}
