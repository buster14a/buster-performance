#!/bin/bash
# Run with parent and candidate buster-wf binaries. Exercise both sides of the
# sparse binding reset, including distances divisible by 256 from the limit.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
parent=$(realpath "$1")
candidate=$(realpath "$2")
work=$(mktemp -d "${TMPDIR:-/tmp}/check-batch-6506.XXXXXX")
cd "$work"
trap 'printf "Failed case in %s\n" "$work" >&2' ERR
clang -std=c17 -Wall -Wextra -Werror -O2 "$here/generate-protos.c" -o emit
touch a.c b.c c.c
cat >shared.h <<'HEADER'
extern int take1(int);
extern int take2(char);
extern void take3(void);
extern long take4(long);
extern char *take5(void);
extern int take6(void);
extern int take7(int, int);
extern int take8(char);
extern int take9(int);
extern int take10(double);
static inline int add1(int a) { return a + 1; }
HEADER
printf '#buster-wf-manifest-v1\n' >forward
printf '#buster-wf-manifest-v1\n' >reverse
for i in $(seq 1 64); do
    if ((i <= 4)); then
        n=$((49 + i))
    elif ((i <= 32)); then
        n=$((256 * ((i - 5) / 2 + 1) + i % 2 + 25))
    else
        n=$((4025 + i))
    fi
    {
        echo '#include "shared.h"'
        ./emit "$i" "$n"
        echo "int pop(void) { return add1(take7(1, 2)) + take2((char)7); }"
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
