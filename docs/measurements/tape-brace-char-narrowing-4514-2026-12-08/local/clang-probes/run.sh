#!/usr/bin/env bash
# run.sh CLANG HEAD BASE: each line of cases.txt as a unit of its own, against clang's -Wconstant-conversion (or
# -Wbraced-scalar-init, which the path doesn't say: a unit it gives must leave), and whether each binary's tape path
# leaves it for -Wconstant-conversion (BUSTER_TEST_TAPE_BAILS). A line is one unit: file-scope declarations, or a
# function whose body holds a local's or a compound literal's case.
set -uo pipefail
export LC_ALL=C
clang=$1; head=$2; base=$3
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
bail() { rm -f "$work/b.txt"; BUSTER_TEST_TAPE_BAILS="$work/b.txt" "$1" -c --tape "$2" -o "$work/o.o" > /dev/null 2>&1; if grep -q 'Wconstant-conversion' "$work/b.txt" 2>/dev/null; then echo 1; else echo 0; fi; }
agree=0; total=0; n=0
printf 'clang\thead\tbase\tunit\n'
while IFS= read -r line; do
    n=$((n + 1)); f=$(printf '%s/%02d.c' "$work" "$n"); printf '%s\n' "$line" > "$f"
    c=$("$clang" -fsyntax-only "$f" 2>&1 | grep -c 'Wconstant-conversion\|Wbraced-scalar-init'); [ "$c" -gt 0 ] && c=1
    h=$(bail "$head" "$f"); b=$(bail "$base" "$f"); total=$((total + 1)); [ "$c" = "$h" ] && agree=$((agree + 1))
    printf '%s\t%s\t%s\t%s\n' "$c" "$h" "$b" "$line"
done < cases.txt
echo "head: $agree of $total match clang"
