#!/usr/bin/env bash
# Exercise joins and truncation with the first deterministic clock trace.
set -euo pipefail
export LC_ALL=C
clock=$1/changed/on/clocks.tsv
fail() {
    local expected=$1 status=0
    shift
    sed "$@" "$clock" | ./turns >/dev/null 2>/dev/null || status=$?
    test "$status" -eq "$expected"
}
fail 3 '$d'
fail 3 '5,$d'
fail 3 '/\tverify\t/d'
fail 3 '/\tresume\t/d'
fail 2 '1s/\t/ /'
fail 2 '2s/^[^\t]*\t./sweep-clock-v1\tf/'
fail 2 '/\tsuperseded\t/s/\.00000000/.00000001/'
fail 2 '/\tsuperseded\t/s/000000003b9aca00/000000003b9aca01/'
fail 2 '1s/1000000000/18446744073709551616/'
fail 2 '1s/1000000000/-1/'
fail 2 '1s/0$/4294967296/'
fail 2 '/\toversize\t/d'
fail 2 '/\toversize\t/p'
fail 2 '/\tadmit\t/p'
fail 2 '1p'
fail 2 '/\trequest\t/p'
fail 2 '/\tcell\t/p'
fail 2 '/\tsuperseded\t/p'
fail 2 '/\tentry\t/s/\t0$/\t1/'
fail 2 '/\theld\t/s/\t0$/\t1/'
fail 2 's/clock-v1/clock-v2/'
echo 'Clock join, status, interval, oversize and truncation checks passed'
