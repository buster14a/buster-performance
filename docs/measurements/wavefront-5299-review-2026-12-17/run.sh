#!/usr/bin/env bash
# Run in a private directory on benchpress with stock/ and probe/ prepared.
set -euo pipefail
export LC_ALL=C
export EXCLUSIVE_OWNER="${EXCLUSIVE_OWNER:?choose a lock owner}"
export EXCLUSIVE_TITLE="Wavefront review coverage and parity"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5299
unset BUSTER_9700X_HELD
root=$PWD
host=$HOME/buster-fast-bench
clang=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
run_locked() {
    "$host/exclusive.sh" timeout -k 5 90 bash -ec '
        test "$BUSTER_9700X_HELD" = 1
        grep -q "FLOCK.*WRITE" /proc/$$/fdinfo/9
        printf "locked cpu2 sibling10_online=%s utc=%s\n" "$(cat /sys/devices/system/cpu/cpu10/online)" "$(date -u +%T)" >&2
        exec taskset -c 2 "$@"
    ' -- "$@"
}
for variant in stock probe; do
    (cd "$variant" && run_locked "$clang" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o "../$variant-cc")
done
sha256sum stock-cc probe-cc
for name in sqlite3 raddbg radbin lnk shell lua33 musl1336; do
    printf "=== %s ===\n" "$name"
    source workloads.sh
    for variant in stock probe; do
        out=$root/out-$name-$variant
        mkdir "$out"
        cd "$out"
        extra=()
        case "$name" in
            radbin|lnk|raddbg) cd "$fixtures/rad/raddebugger/build"; extra=(-o "$out/$name.o") ;;
        esac
        run_locked "$root/$variant-cc" -c -w "${args[@]}" "${extra[@]}" 2>"$root/$name-$variant.txt"
        cd "$root"
        (cd "$out" && sha256sum *.o | sha256sum)
    done
    diff -qr "out-$name-stock" "out-$name-probe" || {
        cmp -l "out-$name-stock/$name.o" "out-$name-probe/$name.o" | head -15 || true
        printf 'Inspect mismatches before using this record\n'
    }
    printf '%s objects=' "$name"
    find "out-$name-probe" -name '*.o' | wc -l
done
