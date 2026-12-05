#!/bin/bash
# For list 1's units in the types family, the type keywords each unit's own file spells (headers aside): which of
# _Complex, __int128, _BitInt, _Float16 (with __fp16 and __bf16), __float128 (with _Float128), _Atomic it holds.
# A grep of the source, untimed, no compile. usage: types.sh CORPUS... (from main's tree) > results/types.tsv
. "$(dirname "$0")/common.sh"
cd $W/main
for c in "$@"; do
    awk -F'\t' -v list1=1 -f $W/scripts/families.awk $W/results/census/$c.tsv | awk -F'\t' '$1 ~ /^types/ {print $3}' |
    while read -r f; do
        k=""
        grep -q -E '\b_Complex\b|\bcomplex\b' "$f" && k="$k _Complex"
        grep -q -E '__int128|__uint128' "$f" && k="$k __int128"
        grep -q -E '\b_BitInt\b' "$f" && k="$k _BitInt"
        grep -q -E '\b(_Float16|__fp16|__bf16)\b' "$f" && k="$k _Float16"
        grep -q -E '\b(__float128|_Float128)\b' "$f" && k="$k __float128"
        grep -q -E '\b_Atomic\b' "$f" && k="$k _Atomic"
        printf '%s\t%s\t%s\n' "$c" "$f" "${k:- (none)}"
    done
done
