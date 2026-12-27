#!/bin/bash
# Check the linked addresses, including private helpers of standalone stages.
set -euo pipefail
export LC_ALL=C
prefix=$1
shift
for sym in "$@"; do
    unset offsets
    declare -A offsets=()
    for pad in 0 1056 2112 3168; do
        addr=$(nm -n "$prefix$pad" | awk -v sym="$sym" '$3==sym{print $1}')
        [[ $addr =~ ^[[:xdigit:]]+$ ]]
        off=$((16#$addr % 4096))
        printf 'placement %s %s 0x%s page_off=0x%03x line_off=0x%02x\n' "$prefix$pad" "$sym" "$addr" "$off" "$((off%64))"
        offsets[$off]=1
    done
    test "${#offsets[@]}" -eq 4
done
