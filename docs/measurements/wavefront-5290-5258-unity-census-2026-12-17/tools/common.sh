#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
export TZ=UTC
export EXCLUSIVE_OWNER="agy-5290-5258"
export EXCLUSIVE_TITLE="${EXCLUSIVE_TITLE:-Pre-build census (#5290/#5258)}"
export EXCLUSIVE_LINK="${EXCLUSIVE_LINK:-https://github.com/buster14a/buster/issues/5290}"
unset BUSTER_9700X_HELD
ROOT="$HOME/buster-fast-bench/census-5290-5258"
HOST_DIR="$HOME/buster-fast-bench"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"

run_locked_cpu2() {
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
        exit "$rc"
    ' -- "$@"
}

run_locked_cores07() {
    local tmo="${LOCK_TIMEOUT:-120}"
    "$HOST_DIR/exclusive.sh" timeout -k 5 "$tmo" bash -ec '
        test "$BUSTER_9700X_HELD" = 1
        grep -q "FLOCK.*WRITE" /proc/$$/fdinfo/9
        printf "[pre] cores0-7 sibling10=%s utc=%s load=%s\n" \
            "$(cat /sys/devices/system/cpu/cpu10/online)" \
            "$(date -u +%T)" \
            "$(cut -d" " -f1-3 /proc/loadavg)" >&2
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6 >&2
        taskset -c 0-7 "$@"
        rc=$?
        printf "[post] utc=%s load=%s rc=%d\n" \
            "$(date -u +%T)" \
            "$(cut -d" " -f1-3 /proc/loadavg)" "$rc" >&2
        exit "$rc"
    ' -- "$@"
}
