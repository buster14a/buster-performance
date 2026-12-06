#!/usr/bin/env bash
# Compare retained round-zero objects, including ELF section contents, without changing the files.
set -euo pipefail
export LC_ALL=C
work=$(realpath -- "${1:?object directory}")
tmp=$(mktemp -d)
trap 'rm -f -- "$tmp/base" "$tmp/neon"; rmdir -- "$tmp"' EXIT
sections()
{
    readelf -SW "$1" | sed -nE 's/^ *\[ *[0-9]+\] +(\..*)/\1/p' | awk '{print $1, $2, $4, $5}' |
    while read -r name type offset size; do
        digest=NOBITS
        if [[ $type != NOBITS ]]; then
            digest=$(dd if="$1" iflag=skip_bytes,count_bytes bs=64K skip="$((16#$offset))" count="$((16#$size))" status=none | sha256sum | cut -d' ' -f1)
        fi
        printf '%s %s %s %s\n' "$name" "$type" "$((16#$size))" "$digest"
    done | sort -k1,1
}
printf 'unit\tsection\tbase_bytes\tneon_bytes\tbase_sha256\tneon_sha256\tcomparison\n'
for unit in sqlite raddbg metagen server radbin radlink assets synthetic intrinsic; do
    base="$work/$unit-base.o"; neon="$work/$unit-neon.o"
    result=identical
    if ! cmp -s -- "$base" "$neon"; then result=different; fi
    for role in base neon; do
        obj=${!role}
        producer=$(readelf -p .comment "$obj" | sed -n 's/^.*]  //p')
        [[ $producer == 'buster tape' ]]
        sections "$obj" > "$tmp/$role"
    done
    printf '%s\t<file>\t%s\t%s\t%s\t%s\t%s\n' "$unit" "$(stat -c%s "$base")" "$(stat -c%s "$neon")" \
        "$(sha256sum "$base" | cut -d' ' -f1)" "$(sha256sum "$neon" | cut -d' ' -f1)" "$result"
    join -a 1 -a 2 -e - -o 0,1.2,1.3,1.4,2.2,2.3,2.4 "$tmp/base" "$tmp/neon" |
        awk -v u="$unit" 'BEGIN{OFS="\t"} {print u,$1,$3,$6,$4,$7,($2==$5 && $3==$6 && $4==$7?"identical":"different")}'
done
