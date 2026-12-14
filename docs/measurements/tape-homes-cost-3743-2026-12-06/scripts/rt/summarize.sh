#!/bin/bash
# summarize.sh CONFIGS PROGRAM...: CONFIGS a comma list, the first the base. Each program's medians of rounds 1 and up,
# by configuration (task-clock ms, user cycles, user instructions), and each one's change of time against the base's.
. "$(dirname "$0")/common.sh"
median() { sort -g | awk '{ v[NR] = $1 } END { if (NR % 2) print v[(NR + 1) / 2]; else print (v[NR / 2] + v[NR / 2 + 1]) / 2 }'; }
field() { awk -F, -v e="$1" '$3 == e { print $1 }' "${@:2}"; }
configs=$(echo "$1" | tr , ' ')
shift
printf 'program\tconfig\truns\ttask-clock ms\tcycles:u\tinstructions:u\tchange\n'
for p in "$@"; do
    d=$W/results/runtime/$p
    base=
    for c in $configs; do
        files=$(ls $d/$c.*.perf 2>/dev/null | grep -v "\.0\.perf$")
        [ -z "$files" ] && continue
        t=$(for f in $files; do field task-clock $f; done | median)
        [ -z "$base" ] && base=$t
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%+.1f%%\n' $p $c $(echo "$files" | wc -l) $t $(for f in $files; do field cycles:u $f; done | median) $(for f in $files; do field instructions:u $f; done | median) $(awk -v a=$t -v b=$base 'BEGIN{print (a/b-1)*100}')
    done
done
