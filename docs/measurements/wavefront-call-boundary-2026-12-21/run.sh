#!/bin/sh
set -eu
if [ "$#" -ne 1 ]; then
    echo 'Pass the path to one buster-wf-cc binary.' >&2
    exit 2
fi
cc=${HOST_CC:-clang}
src=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
d=$(mktemp -d "${TMPDIR:-/tmp}/buster-return.XXXXXXXX")
trap 'rm -f -- "$d"/*.o "$d"/case; rmdir -- "$d"' EXIT
for part in caller callee report; do
    "$cc" -std=c17 -O2 -Wall -Wextra -Werror -c "$src/$part.c" -o "$d/$part.ref.o"
done
for part in caller callee; do
    "$1" -c "$src/$part.c" -o "$d/$part.wf.o"
done
bad=0
for caller in ref wf; do
    for callee in ref wf; do
        "$cc" -no-pie "$d/report.ref.o" "$d/caller.$caller.o" "$d/callee.$callee.o" -o "$d/case"
        printf 'caller=%s callee=%s  ' "$caller" "$callee"
        rc=0
        timeout 5 "$d/case" || rc=$?
        if [ "$rc" -gt 1 ] || { [ "$caller" = ref ] && [ "$callee" = ref ] && [ "$rc" -ne 0 ]; }; then
            echo 'Run failed or reference was incorrect.' >&2
            exit 2
        fi
        if [ "$rc" -ne 0 ]; then
            bad=1
        fi
    done
done
exit "$bad"
