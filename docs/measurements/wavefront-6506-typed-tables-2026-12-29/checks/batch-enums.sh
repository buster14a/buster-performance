#!/bin/bash
# Run with parent and candidate buster-wf binaries. Exercise both sides of the
# 4096-name sparse reset and verify the reused header actually got a sticky hit.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
parent=$(realpath "$1")
candidate=$(realpath "$2")
work=$(mktemp -d "${TMPDIR:-/tmp}/check-batch-6506.XXXXXX")
cd "$work"
trap 'printf "Failed case in %s\n" "$work" >&2' ERR
clang -std=c17 -Wall -Wextra -Werror -O2 "$here/generate-enums.c" -o emit
cat >shared.h <<'HEADER'
enum Prelude { t0 = 9, t1, t2, t3, t4, t5, t6, t7, t8, t9, t10, t11, t12 };
typedef struct { int a, b; } Numbers;
static inline int twice(int a) { return a + a + t0; }
HEADER
printf '#buster-wf-manifest-v1\n' >forward
printf '#buster-wf-manifest-v1\n' >reverse
for i in $(seq 1 64); do
    if ((i <= 4 || i % 4 == 0)); then
        n=$((9 + i * 16))
    else
        n=$((4056 + i))
    fi
    {
        echo '#include "shared.h"'
        ./emit "$i" "$n"
        echo "int pop(void) { return twice(t10) + (int)(e$((n - 1)) & 255); }"
    } >u"$i".c
    printf "job j%d\nsrc u%d.c\nobj out/%d.o\ndep \ntarget \n" "$i" "$i" "$i" >>forward
    j=$((65 - i))
    printf "job j%d\nsrc u%d.c\nobj out/%d.o\ndep \ntarget \n" "$j" "$j" "$j" >>reverse
done
for target in 0 256; do
    flags=(-std=c17 -w -c)
    if ((target)); then flags+=(--tile-target "$target"); fi
    for who in parent candidate; do
        mkdir out
        for i in $(seq 1 64); do
            "${!who}" "${flags[@]}" "u$i.c" -o "out/$i.o"
        done
        mv out "$who-$target"
        diff -qr parent-0 "$who-$target"
        for order in forward reverse; do
            mkdir out
            "${!who}" "${flags[@]}" --preamble-stats "@$order" >stats 2>&1 || { tail -12 stats; false; }
            diff -qr parent-0 out
            printf '%s %d %s ' "$who" "$target" "$order"
            grep -E 'preamble pool: .*sticky=[1-9][0-9]* ' stats
            mv out "$who-$target-$order"
        done
    done
done
(cd parent-0; sha256sum *.o | sha256sum)
trap - ERR
cd /
rm -rf -- "$work"
