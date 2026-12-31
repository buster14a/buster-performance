#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Recreate the generated tests and verify the post-correction results independently.
set -euo pipefail
export LC_ALL=C BUSTER_TOOLCHAIN=path
if [[ $# != 2 ]]; then
    echo "usage: bash check-spellings.sh REPLAY_DIRECTORY NEW_DIRECTORY" >&2
    exit 2
fi
w=$(realpath -e -- "$1")
k=$(cd "$(dirname "$0")/.." && pwd -P)
r=$(dirname "$k")
mkdir -- "$2"
cd -- "$2"
out=$PWD
mapfile -d '' -t host < "$w/host.args"
flags=(-std=c17 -O0 -fno-strict-aliasing -fsigned-char -ffp-contract=off
       -Wall -Wextra -Werror -Wno-unused-function -Isrc -Isrc/tests/compiler/opt)
mkdir d1 d2 d3 mixed
for gen in decls redeclarations; do
    clang -std=c17 -O2 -Wall -Wextra -Werror "$r/$gen.c" -o "$gen"
done
(cd d1 && ../decls)
(cd d2 && ../decls plain)
(cd d3 && ../redeclarations)
for group in d1 d2 d3; do
    (cd "$group" && sha256sum *.c | cmp - "$k/generated/$group-c.sha256")
done
while read -r name src; do
    cp "$src" "mixed/$name"
done < "$k/generated/mixed.tsv"
[[ $(find mixed -name '*.c' | wc -l) == 768 ]]
echo "PASS 3,584 generated source digests and 768 mixed inputs"
(
    cd "$w/resolved"
    src=src/tests/compiler/opt/b1.c
    clang "${host[@]}" "${flags[@]}" "$src" -lm -o "$out/demand"
    sed 's/cfg.opt_level = WF_OPT_O1;/cfg.opt_level = WF_OPT_O1; cfg.eager_decls = true;/' "$src" > "$out/early.c"
    grep -Fq 'cfg.eager_decls = true;' "$out/early.c"
    clang "${host[@]}" "${flags[@]}" "$out/early.c" -lm -o "$out/early"
)
for level in 1 2; do
    hashes="$k/generated"
    if [[ $level == 1 ]]; then hashes="$hashes/o1"; fi
    for arm in demand early; do
        reader="$out/$arm"
        opts=()
        if [[ $arm == early ]]; then opts=(--opt-eager-decls); fi
        if [[ $level == 2 ]]; then
            reader="$w/resolved/b1"
            if [[ $arm == early ]]; then reader="$w/resolved/eager"; fi
        fi
        for group in d1 d2 d3 mixed; do
            dir="$out/$arm-O$level-$group"
            mkdir "$dir"
            if [[ $group != mixed ]]; then
                (
                    cd "$dir"
                    for file in "$out/$group"/*.c; do
                        stem=${file##*/}
                        "$reader" --file "$file" --dump-bin "${stem%.c}.ir" > "$stem.log" 2>&1
                    done
                    sha256sum *.ir | cmp - "$hashes/$group-resolved-ir.sha256"
                )
                expected="$hashes/$group-resolved-o.sha256"
                tiles=(0 64)
            else
                expected="$hashes/mixed-resolved.sha256"
                tiles=(0 64 1024)
            fi
            for tile in "${tiles[@]}"; do
                (
                    mkdir "$dir/t$tile"
                    cd "$dir/t$tile"
                    "$w/resolved/buster-opt" -w -O"$level" --tile-target "$tile" --opt-verify --opt-strict \
                        "${opts[@]}" -c "$out/$group"/*.c > cc.log 2>&1
                    sha256sum *.o | cmp - "$expected"
                )
            done
            echo "PASS $arm O$level $group, tiles ${tiles[*]}"
        done
    done
done
echo "PASS 14,336 raw dumps, 28,672 ordinary and 9,216 mixed objects"
