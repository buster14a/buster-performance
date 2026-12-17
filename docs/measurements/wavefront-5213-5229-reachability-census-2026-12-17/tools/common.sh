#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
export TZ=UTC
export EXCLUSIVE_OWNER="agy-census-5213-5229"
export EXCLUSIVE_TITLE="${EXCLUSIVE_TITLE:-Pre-build census (#5213/#5229)}"
export EXCLUSIVE_LINK="${EXCLUSIVE_LINK:-https://github.com/buster14a/buster/issues/5213}"
unset BUSTER_9700X_HELD
ROOT="$HOME/buster-fast-bench/census-5213-5229"
HOST_DIR="$HOME/buster-fast-bench"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"

run_locked() {
    local tmo="${LOCK_TIMEOUT:-120}"
    "$HOST_DIR/exclusive.sh" timeout -k 5 "$tmo" bash -ec '
        test "$BUSTER_9700X_HELD" = 1
        grep -q "FLOCK.*WRITE" /proc/$$/fdinfo/9
        printf "[lock] cpu2 sibling10=%s utc=%s load=%s\n" \
            "$(cat /sys/devices/system/cpu/cpu10/online)" \
            "$(date -u +%T)" \
            "$(cut -d" " -f1-3 /proc/loadavg)" >&2
        exec taskset -c 2 "$@"
    ' -- "$@"
}

run_locked_with_ps() {
    local tmo="${LOCK_TIMEOUT:-120}"
    "$HOST_DIR/exclusive.sh" timeout -k 5 "$tmo" bash -ec '
        test "$BUSTER_9700X_HELD" = 1
        grep -q "FLOCK.*WRITE" /proc/$$/fdinfo/9
        printf "[pre] cpu2 sibling10=%s utc=%s load=%s\n" \
            "$(cat /sys/devices/system/cpu/cpu10/online)" \
            "$(date -u +%T)" \
            "$(cut -d" " -f1-3 /proc/loadavg)" >&2
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6 >&2
        taskset -c 2 "$@"
        rc=$?
        printf "[post] utc=%s load=%s rc=%d\n" \
            "$(date -u +%T)" \
            "$(cut -d" " -f1-3 /proc/loadavg)" "$rc" >&2
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6 >&2
        exit "$rc"
    ' -- "$@"
}
