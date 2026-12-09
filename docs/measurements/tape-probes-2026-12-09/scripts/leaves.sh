#!/usr/bin/env bash
# leaves.sh COMPILER CLANG DIR FLAGS...: for each DIR/*.c, whether clang is silent and whether the tape path leaves
compiler=$1; clang=$2; dir=$3; shift 3
tmp=$(mktemp -d)
for f in "$dir"/*.c; do
    k=$(basename "$f" .c)
    quiet=yes
    if [ -n "$("$clang" -fsyntax-only -march=native "$@" "$f" 2>&1 | head -1)" ]; then quiet=no; fi
    rm -f "$tmp/b"
    BUSTER_TEST_TAPE_BAILS=$tmp/b "$compiler" -c "$@" "$f" -o "$tmp/o.o" > /dev/null 2> "$tmp/err"
    status=$?
    reason=-
    if [ -s "$tmp/b" ]; then reason=$(head -1 "$tmp/b" | sed "s| $dir.*||; s|\t.*||" | cut -c1-110); fi
    printf '%s\t%s\t%s\t%s\n' "$k" "$quiet" "$status" "$reason"
done
rm -rf "$tmp"
