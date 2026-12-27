#!/bin/bash
# build6247.sh OUT. One Release object at eight offsets in .text.
set -euo pipefail
out=$1
mkdir -p "$out"
clang -std=gnu17 -O3 -g -fwrapv -funsigned-char -fno-strict-aliasing -fno-stack-protector -Wall -Werror -fno-pie \
    -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5 \
    -c "$(dirname "$0")/resolve.c" -o "$out/resolve.o"
nm -P -t d --defined-only "$out/resolve.o" > "$out/resolve.nm"
for pad in 0 528 1056 1584 2112 2640 3168 3696; do
    printf '.globl buster_perf6247_pad\n.set buster_perf6247_pad, %d\n.text\n.balign 16\n.space %d\n' "$pad" "$pad" |
        clang -x assembler -c - -o "$out/pad.o"
    clang -static -fuse-ld=lld "$out/pad.o" "$out/resolve.o" -o "$out/resolve-$pad"
    # Check every text symbol in the resolver, including local helpers.
    nm -P -t d --defined-only "$out/resolve-$pad" | awk -v pad="$pad" '
        NR == FNR { if ($2 ~ /^[Tt]$/) { f[$1] = 1; n++ } next }
        $1 in f { print $1, $3 - pad; n-- }
        $1 == "buster_perf6247_pad" && $2 == "A" && $3 == pad { labeled = 1 }
        END { if (n || !("main" in f) || !labeled) exit 1 }
    ' "$out/resolve.nm" - > "$out/addresses-$pad"
    cmp "$out/addresses-0" "$out/addresses-$pad"
done
