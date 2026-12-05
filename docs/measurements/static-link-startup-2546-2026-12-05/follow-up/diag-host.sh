#!/bin/bash
set -euo pipefail
cd ~/buster-fast-bench/2546-6b13fa4b
tag=${1:?tested source label}
case $tag in
    selected|columns) patch=$tag.diff ;;
    fragments) patch=fragments.diff ;;
    *) exit 2 ;;
esac
export tag patch
./run bash -c 'set -e
    cd src
    git diff > ../last-production.diff
    git apply -R ../last-production.diff
    git apply "../$patch"
    cp src/buster/compiler/c_checker_driver.c ../pre-probe-driver.c
    python3 ../instrument-driver.py
    ./build.sh --config Release
    cp build/compiler "../$tag-probe"
    cp ../pre-probe-driver.c src/buster/compiler/c_checker_driver.c
    cd ..
    bash measure-plain.sh "$tag-probe" "$tag" > "$tag-plain.tsv"
    cmp "/tmp/buster-2546-6b13fa4b/untimed-$tag/elf" "/tmp/buster-2546-6b13fa4b/fragments/puts-static-base"
    work=/tmp/buster-2546-6b13fa4b/untimed-$tag
    out=$PWD/results/untimed-$tag
    export XDG_CACHE_HOME=$work/cache LC_ALL=C BUSTER_EXIT_HELPER=0
    unset BUSTER_ARENA_POOL BUSTER_HUGE_PAGES
    taskset -c 2 gdb -nx -q --batch -x results/warm-driver-tmp-combined/repeat.gdb --args "$PWD/$tag-probe" -static "$work/hello.c" -o "$work/warm" > "$out/repeat.log" 2> "$out/repeat-times.log"
    cmp "$work/warm" "$work/elf"
    test "$("$work/warm")" = hello
    test "$(grep -c "^plain-link-ns" "$out/repeat-times.log")" = 12' > "$tag-probe.log" 2>&1
