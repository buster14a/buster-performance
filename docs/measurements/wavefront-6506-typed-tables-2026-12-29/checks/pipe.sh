#!/bin/bash
# Run in the buster repository. Both drivers must support --wf-pipe and the ordinary serial path.
set -euo pipefail
export LC_ALL=C
parent=$(realpath "$1")
candidate=$(realpath "$2")
work=$(mktemp -d "${TMPDIR:-/tmp}/6506-pragma.XXXXXX")
cd src/samples/compiler/values
trap 'printf "Failed case in %s\n" "$work" >&2' ERR
"$parent" -w -c pragma_in_body.c -o "$work/base.o"
"$candidate" -w -c pragma_in_body.c -o "$work/now.o"
cmp "$work/base.o" "$work/now.o"
printf 'tile\tparent\tcandidate\n'
for i in $(seq 4 640); do
    printf '%d' "$i"
    for a in parent candidate; do
        obj=$work/$a-$i.o
        if timeout 20 "${!a}" --wf-pipe --tile-target "$i" -w -c pragma_in_body.c -o "$obj" >"$work/$a-$i.log" 2>&1; then
            if cmp -s "$work/base.o" "$obj"; then
                result=identical
            else
                result=different
            fi
        else
            rc=$?
            test "$rc" = 1
            result=refusal
        fi
        printf '\t%s' "$result"
    done
    printf '\n'
    test "$result" = identical
done
trap - ERR
rm -rf -- "$work"
