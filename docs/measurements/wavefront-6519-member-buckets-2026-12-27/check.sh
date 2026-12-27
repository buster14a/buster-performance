#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail
what=$1
arm=${2:-od}
if [[ ${3:-} != locked ]]; then
    export EXCLUSIVE_OWNER=codex-6519-6b312b3d
    export EXCLUSIVE_TITLE="Wavefront #6519 validation, $what $arm"
    export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6519
    exec ~/buster-fast-bench/exclusive.sh timeout -k 5 113 bash "$0" "$what" "$arm" locked
fi
test "$BUSTER_9700X_HELD" = 1
status() {
    date -u +%FT%TZ
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head || true
    cat /proc/loadavg
}
status
export LC_ALL=C
export TMPDIR="$PWD/temp"
mkdir -p "$TMPDIR"
trap status EXIT
clang_path=(~/.cache/buster/benchpress-clang/*/bin/clang)
export PATH=${clang_path[0]%/*}:$PATH
compiler=$PWD/pads/$arm-0
case $what in
    siblings)
        clang --version
        mapfile -d '' -t zen <zen5
        build_driver() {
            local -a flags link
            read -ra flags < <(sed -n "s/^$1 compile //p" tools/wavefront/drivers.flags)
            read -ra link < <(sed -n "s/^$1 link //p" tools/wavefront/drivers.flags)
            clang "${zen[@]}" "${flags[@]}" -Isrc "tools/wavefront/$2" -o "pads/$1" "${link[@]}"
        }
        build_driver buster-wf wf_driver.c &
        driver=$!
        build_driver buster-wf-opt wf_opt_cc.c &
        opt=$!
        clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_calls.c -o bin/wf_calls
        bin/wf_calls self-test
        wait "$driver"
        wait "$opt"
        sha256sum bin/{wf_calls,wf_gates} pads/buster-wf{,-opt}
        ;;
    calls)
        bin/wf_calls run --config base --cases 1..1500 --known tests/wavefront/calls/known.tsv --cc "$compiler" --opt "$PWD/pads/buster-wf-opt" --clang "$(command -v clang)" --gcc "$(command -v gcc)" --jobs 4 --no-shrink
        ;;
    *)
        extra=()
        case $what in
            preamble|driver|options) extra+=("$PWD/pads/buster-wf") ;;
        esac
        bin/wf_gates --fixture "$what" "$compiler" "$(command -v clang)" "${extra[@]}"
        ;;
esac
