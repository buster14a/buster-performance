#!/bin/bash
# How many definitions bind a name differently when all are read after the whole unit is declared: with a limit on what each may
# see, and without. usage: binding.sh TRACE_TAPE TAPES KEYS UNIT...   (budget/build.sh's trace-tape)
bin=$1 tapes=$2 keys=$3
shift 3
work=$(mktemp -d)
printf 'unit\tdefinitions\tdiffer_with_a_limit\tdiffer_without\n'
for u in "$@"; do
    for how in eager late free; do
        "$bin" time "$tapes/$u.tape" "$keys/$u.key" "$keys/$u.headers.key" bind-$how-digest 2> /dev/null | grep -E '^[0-9]+\s[0-9]+\s[0-9a-f]{16}$' > "$work/$how"
    done
    printf '%s\t%s\t%s\t%s\n' "$u" "$(wc -l < "$work/eager")" "$(diff "$work/eager" "$work/late" | grep -c '^<')" "$(diff "$work/eager" "$work/free" | grep -c '^<')"
done
rm -r "$work"
