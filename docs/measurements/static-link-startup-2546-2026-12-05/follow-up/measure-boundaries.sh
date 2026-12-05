#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
./run bash -c '
    set -euo pipefail
    cd src
    cmp src/buster/compiler/c_checker_driver.c ../pre-probe-driver.c
    trap "cp ../pre-probe-driver.c src/buster/compiler/c_checker_driver.c" EXIT
    python3 ../instrument-driver.py
    python3 ../instrument-selection.py
    ./build.sh --config Release
    cp build/compiler ../columns-boundary-probe
    cp ../pre-probe-driver.c src/buster/compiler/c_checker_driver.c
    trap - EXIT
    cd ..
    for i in 1 2 3; do
        tag=columns-boundaries-$i
        bash measure-plain.sh columns-boundary-probe "$tag" > "$tag-plain.tsv"
        work=/tmp/buster-2546-6b13fa4b/untimed-$tag
        cmp "$work/elf" /tmp/buster-2546-6b13fa4b/untimed-columns/elf
        out=$PWD/results/untimed-$tag
        XDG_CACHE_HOME=$work/cache LC_ALL=C BUSTER_EXIT_HELPER=0 taskset -c 2 gdb -nx -q --batch -x results/warm-driver-tmp-combined/repeat.gdb --args "$PWD/columns-boundary-probe" -static "$work/hello.c" -o "$work/warm" > "$out/repeat.log" 2> "$out/repeat-times.log"
        cmp "$work/warm" "$work/elf"
        test "$("$work/warm")" = hello
        test "$(grep -c "^plain-link-ns" "$out/repeat-times.log")" = 12
    done'
