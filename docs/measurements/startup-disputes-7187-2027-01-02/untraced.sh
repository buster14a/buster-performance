#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Original hold and measure.mk adapted from relink-qualification at f9debacd24.
set -euo pipefail
export EXCLUSIVE_OWNER=codex-7187-6b38a4c7
export EXCLUSIVE_TITLE="Buster #7187 untraced startup pairs"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/7187
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000
snapshot() {
    date -u --iso-8601=ns
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n '1,10{s/ *$//;p}'
    cat /proc/loadavg
}
verify() {
    sha256sum --quiet -c freeze.sha256 -c probes.sha256 -c sources.sha256
    (cd lists && sha256sum --quiet -c ../lists.sha256)
    (cd bins && sha256sum --quiet -c ../four.sha256)
}
if [[ $# = 1 ]]; then
    [[ "$1" =~ ^B0[012][0-9]$ && "$BUSTER_9700X_HELD" = 1 ]]
    set -C
    exec >"holds/$1.log" 2>&1
    snapshot
    head -1 /var/lib/buster-9700x/owner | cut -d' ' -f1-2 | grep -F "$EXCLUSIVE_OWNER"
    grep -m1 '^model name' /proc/cpuinfo | grep -F 9700X
    uname -srm
    getconf GNU_LIBC_VERSION
    test "$(cat /proc/sys/kernel/randomize_va_space)" = 2
    test "$(getconf PAGESIZE)" = 4096
    test "$(awk '/^Cpus_allowed_list:/{print $2}' /proc/self/status)" = 2
    test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2
    test "${#PWD}" = 53
    echo 'cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53'
    verify
    sha256sum freeze.sha256
    mkdir raw
    tools/pair 0
    mv -T raw "records/$1"
    verify
    sha256sum "records/$1"/*.log
    snapshot
    echo "complete $1"
else
    test "$#" = 0 && test -z "${BUSTER_9700X_HELD:-}" || exit 1
    mkdir holds queue records
    for b in B0{00..29}; do
        test ! -f STOP
        "$HOME/buster-fast-bench/exclusive.sh" timeout -k 4 100 taskset -c 2 \
            bash untraced.sh "$b" >"queue/$b.outer" 2>&1
        grep -Fx "complete $b" "holds/$b.log"
    done
    echo 'COMPLETE'
fi
