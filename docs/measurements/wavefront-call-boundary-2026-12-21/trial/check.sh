#!/bin/sh
set -eu
# Pass one candidate compiler path and any extra compile flags as separate arguments.
if [ "$#" -lt 1 ]; then
    echo 'Pass the candidate compiler as the first argument.' >&2
    exit 2
fi
host=${HOST_CC:-clang}
src=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
d=$(mktemp -d "${TMPDIR:-/tmp}/buster-calls.XXXXXXXX")
trap 'rm -f -- "$d"/*.o "$d"/probe; rmdir -- "$d"' EXIT
for part in score caller callee; do
    "$host" -std=c17 -O2 -Wall -Wextra -Werror -c "$src/$part.c" -o "$d/$part.h.o"
done
test_pair() {
    printf '%s\n' "$1"
    "$host" -no-pie "$d/score.h.o" "$d/caller.$2.o" "$d/callee.$3.o" -o "$d/probe" || return 2
    timeout 5 "$d/probe"
}
test_pair 'Reference caller and callee' h h || { echo 'Reference failed. Stop.' >&2; exit 2; }
for part in caller callee; do
    "$@" -c "-I$src" "$src/$part.c" -o "$d/$part.c.o" || { echo "Candidate could not compile $part" >&2; exit 2; }
done
bad=0
test_pair 'Candidate caller with reference callee' c h || bad=1
test_pair 'Reference caller with candidate callee' h c || bad=1
test_pair 'Candidate caller and callee' c c || bad=1
exit "$bad"
