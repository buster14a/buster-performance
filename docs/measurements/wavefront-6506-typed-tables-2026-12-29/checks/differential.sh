#!/bin/bash
# Run from a clean directory or supply a new directory under $TMPDIR.
# Each successful comparison covers the complete unstripped relocatable object.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
parent=$(realpath "$1")
candidate=$(realpath "$2")
mode=$3
suite=$4
lo=${5:-0}
hi=${6:-127}
rows=${7:-87}
case "$suite" in
    integer) src=generate ;;
    strings|template|decls|offsets|enums|series|wide|matrix|aliases|records|protos|queue) src=generate-$suite ;;
    *) echo "unknown generator $suite" >&2; exit 1 ;;
esac
work=$(mktemp -d "${TMPDIR:-/tmp}/check-6506.XXXXXX")
cd "$work"
trap 'echo "Failed test files in $work" >&2' ERR
clang -std=c17 -O2 -Wall -Wextra -Werror "$here/$src.c" -o emit
clang -std=c17 -O2 -Wall -Wextra -Werror -c "$here/main.c" -o main.o
touch a.c b.c c.c
printf 'suite\tmode\tseed\trows\tobjects\tref\tsha256\n'
for id in $(seq "$lo" "$hi"); do
    ./emit "$id" "$rows" >unit.c
    clang -std=c17 -w -O0 -c unit.c -o clang.o
    clang -no-pie main.o clang.o -o ref
    ./ref >reference
    count=0
    for t in 0 ${TILES:-256 511 4096 49152}; do
        tile=()
        if test "$t" != 0; then tile=(--tile-target "$t"); fi
        for who in parent candidate; do
            if ! "${!who}" -std=c17 -c -w "$mode" "${tile[@]}" unit.c -o "$who-$t.o" >"$who-$t.log" 2>&1; then
                echo "REJECT $suite $mode $id $rows $who $t" >&2
                tail -c 512 "$who-$t.log" >&2
                false
            fi
            if test "$who" = candidate; then
                cmp "parent-$t.o" "candidate-$t.o"
            fi
            if test "$t" != 0; then
                cmp "$who-$t.o" "$who-0.o"
            else
                clang -no-pie main.o "$who-0.o" -o "$who"
                "./$who" >"$who.out"
                cmp reference "$who.out"
            fi
        done
        count=$((count+1))
    done
    printf '%s\t%s\t%d\t%d\t%d\t%s\t%s\n' "$suite" "$mode" "$id" "$rows" "$count" "$(cat reference)" "$(sha256sum candidate-0.o |cut -d ' ' -f1)"
done
trap - ERR
cd /
rm -rf -- "$work"
