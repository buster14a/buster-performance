#!/bin/bash
# Run with parent and candidate buster-wf binaries. Exercise both sides of the
# sparse tag and name resets. Require reuse of the header in the preamble pool.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
parent=$(realpath "$1")
candidate=$(realpath "$2")
work=$(mktemp -d "${TMPDIR:-/tmp}/check-batch-6506.XXXXXX")
cd "$work"
trap 'printf "Failed case in %s\n" "$work" >&2' ERR
clang -std=c17 -Wall -Wextra -Werror -O2 "$here/generate-records.c" -o emit
cat >shared.h <<'HEADER'
typedef struct Lead Lead;
struct Lead { char a; int b; Lead *c; };
typedef union Prior { short u; double d; } Prior;
struct Token { long x; Prior data; };
static inline int twice(int a) { return a + a + sizeof(Lead); }
HEADER
printf '#buster-wf-manifest-v1\n' >forward
printf '#buster-wf-manifest-v1\n' >reverse
for i in $(seq 1 32); do
    # Each group of 16 produces 17 tags and 18 ordinary bindings.
    if ((i <= 4)); then
        n=$((65 + i))
    elif ((i <= 16)); then
        n=$((926 + 4 * i))
    else
        n=$((3518 + 5 * i))
    fi
    {
        echo '#include "shared.h"'
        ./emit "$i" "$n"
        echo "long pop(void) { return twice(sizeof(Prior)) + sizeof(struct Token) + sizeof(A$((n - 1))); }"
    } >u"$i".c
    printf "job j%d\nsrc u%d.c\nobj out/%d.o\ndep \ntarget \n" "$i" "$i" "$i" >>forward
    j=$((33 - i))
    printf "job j%d\nsrc u%d.c\nobj out/%d.o\ndep \ntarget \n" "$j" "$j" "$j" >>reverse
done
for target in 0 256; do
    flags=(-std=c17 -w -c)
    if ((target)); then flags+=(--tile-target "$target"); fi
    for who in parent candidate; do
        mkdir out
        for i in $(seq 1 32); do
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
