#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# On benchpress, from a private experiment directory. One run per lock.
set -euo pipefail
what=$1
pad=${2:-0}
if [[ ${3:-} != locked ]]; then
    export EXCLUSIVE_OWNER=codex-6519-6b312b3d
    export EXCLUSIVE_TITLE="Wavefront #6519 member layout, $what $pad"
    export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6519
    exec ~/buster-fast-bench/exclusive.sh timeout -k 5 113 taskset -c 2 bash "$0" "$what" "$pad" locked
fi
test "$BUSTER_9700X_HELD" = 1
test "$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2
status() {
    date -u +%FT%TZ
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head || true
    cat /proc/loadavg
}
status
export LC_ALL=C BUSTER_CAMPAIGN_DIRECTORY=$PWD
out=$(mktemp -d /dev/shm/wf6519.XXXXXXXX)
trap 'status; find "$out" -depth -delete' EXIT
unset NEW_FILES EXTRA UNIT LIST SINGLE NO_FILES
lists=lua33,musl1336,ctest220
all=sqlite3,shell,$lists,raddbg,radbin,lnk
case $what in
    cache)
        sha256sum bin/{sample,tokens} pads/{od,of,cd,cf}-0
        bin/sample cold musl1336 0 0 "$out" bin/tokens >raw/tokens-out.tsv 2>raw/tokens.tsv
        wc -l raw/tokens.tsv
        WHOLE=1 bin/sample cold musl1336 5 88 "$out" pads/{od,of,cd,cf}-0 >raw/cache.tsv
        ;;
    dense)
        printf '%s\n' '#include "tests/wavefront/values/memb_sat.c"' >tiny.c
        sha256sum bin/dense tiny.c tests/wavefront/values/memb_sat.c
        for pad in 0 3232 528 1584; do
            sha256sum pads/{od,of,cd,cf}-$pad
            NEW_FILES=1 bin/dense cold dense 8 "$out" pads/{od,of,cd,cf}-$pad >"raw/dense-$pad.tsv"
        done
        ;;
    host)
        uname -srmo
        head -8 /proc/cpuinfo
        cat /sys/kernel/mm/transparent_hugepage/enabled /sys/devices/system/cpu/online /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor
        clang --version
        sha256sum bin/{wf_bench,quad,sample}
        bin/wf_bench --corpora check
        ;;
    layout|independent-layout)
        prefix=
        if [[ $what = independent-layout ]]; then prefix=i; fi
        sha256sum pads/"$prefix"{od,of,cd,cf}-{0,528,1584,3232}
        for target in of cd cf; do
            bin/wf_bench --check-placements pads/"${prefix}od"-{0,528,1584,3232} ::: pads/"$prefix$target"-{0,528,1584,3232}
        done
        ;;
    fresh|new|native|independent)
        mode=cold
        groups=$all
        rounds=8
        prefix=
        case $what in
            new) export NEW_FILES=1; rounds=4 ;;
            native) mode=batch; groups=$lists ;;
            independent) prefix=i; mode=batch; groups=$lists ;;
        esac
        arms=(pads/"$prefix"{od,of,cd,cf}-"$pad")
        sha256sum bin/quad "${arms[@]}"
        bin/quad "$mode" "$groups" "$rounds" "$out" "${arms[@]}" >"raw/$what-$pad.tsv"
        wc -l "raw/$what-$pad.tsv"
        ;;
    pmu)
        sha256sum bin/sample pads/{od,of,cd,cf}-0
        WHOLE=1 bin/sample cold "$lists" 5 6 "$out" pads/{od,of,cd,cf}-0 >raw/pmu.tsv
        ;;
    census)
        sha256sum bin/sample bin/count-??
        bin/sample cold "sqlite3,shell,$lists,raddbg,radbin" 0 0 "$out" bin/count-{od,of,cd,cf} >raw/census-out.tsv 2>raw/census.tsv
        EXTRA='-D__TIME__="12:34:56"' bin/sample cold lnk 0 0 "$out" bin/count-{od,of,cd,cf} >>raw/census-out.tsv 2>>raw/census.tsv
        ;;
    *) exit 2 ;;
esac
