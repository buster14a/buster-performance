#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Relinks every side's Lua programs in prepare.sh's OUTPUT, off-host, after pilot 3 of buster#2042. prepare.sh linked
# the exit spin into the slowdown's programs alone, which moved their code and data: pilot 3's slowdown measured
# +0.6% to +4.8% across the eight link orders around its declared 3%. Every side now links frozen/canary_exit.c's
# object last, the base's and candidate's without a spin and the slowdown's with 3%; the objects differ in two bytes
# of a constant, so each slowdown program must differ from the base's program of its order in those bytes alone.
#   relink.sh OUTPUT ARITHMETIC_LUA CANARY_EXIT_C
set -euo pipefail
export LC_ALL=C TZ=UTC
output=$(realpath -- "$1") arithmetic=$2 source=$3
clang=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang
hash() { sha256sum | cut -d' ' -f1; }
oracle_output=$(hash < "$output/records/oracle-arithmetic.txt")
# The pilots' receipts stay beside the new ones.
mkdir "$output/pilots"
mv -- "$output"/bundle-*.sha256 "$output/sides.tsv" "$output/pilots/"
mv -- "$output/bundle/slowdown/objects/canary_delay.o" "$output/pilots/canary_delay.o"
for side in base candidate slowdown; do
    scale=1000000
    if [[ "$side" == slowdown ]]; then scale=1030000; fi
    bundle="$output/bundle/$side"
    "$clang" -O2 "-DCANARY_SCALE=$scale" -c "$source" -o "$bundle/objects/canary_exit.o"
    while IFS=$'\t' read -r name list; do
        read -r -a order <<< "$list"
        objects=("${order[@]/#/$bundle/objects/}")
        objects=("${objects[@]/%/.o}" "$bundle/objects/canary_exit.o")
        "$clang" --ld-path=/usr/bin/ld.bfd -no-pie -o "$bundle/lua/lua-$name" "${objects[@]}" -lm -ldl
        got=$("$bundle/lua/lua-$name" "$arithmetic" | hash)
        [[ "$got" == "$oracle_output" ]] || { echo "lua $side $name differs from the oracle" >&2; exit 1; }
    done < "$output/records/lua-orders.tsv"
    (cd "$bundle" && find . -type f -print0 | sort -z | xargs -0 sha256sum) > "$output/bundle-$side.sha256"
    printf '%s\tbundle_sha256\t%s\n' "$side" "$(hash < "$output/bundle-$side.sha256")" >> "$output/sides.tsv"
    grep -v -P '^\S+\tbundle_sha256\t' "$output/pilots/sides.tsv" | awk -F '\t' -v s="$side" '$1 == s' >> "$output/sides.tsv"
done
# The layout check: candidate programs are the base's byte for byte, slowdown programs differ in the scale alone.
for order in $(cut -f1 "$output/records/lua-orders.tsv"); do
    cmp -- "$output/bundle/base/lua/lua-$order" "$output/bundle/candidate/lua/lua-$order"
    differing=$( { cmp -l -- "$output/bundle/base/lua/lua-$order" "$output/bundle/slowdown/lua/lua-$order" || true; } | wc -l)
    printf '%s\t%s\n' "$order" "$differing" >> "$output/records/relink-differences.tsv"
    [[ "$differing" -le 4 ]] || { echo "lua-$order: the slowdown differs from the base in $differing bytes" >&2; exit 1; }
done
