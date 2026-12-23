#!/bin/bash
# Asks clang and gcc again about each form of constants.tsv. usage: constants.sh [CLANG [GCC]]; `--write` first writes their
# columns anew instead of comparing them.
cd "$(dirname "$0")" || exit 1
write=0; [ "$1" = --write ] && { write=1; shift; }
head='struct S { int a[4]; int b; }; int x, f(void); const int k = 4, z = 0;'
ask() # COMPILER FORM: has it a value / is it accepted as an integer constant expression / also by -pedantic-errors
{
    local out="" unit
    for unit in "-std=gnu17 -w|enum { N = ($2) };" "-std=gnu17 -w|int a = __builtin_choose_expr(($2), 1, 2);" "-std=c17 -pedantic-errors|_Static_assert(($2) == ($2), \"\");"; do
        # shellcheck disable=SC2086
        if printf '%s\n%s\n' "$head" "${unit#*|}" | "$1" ${unit%%|*} -fsyntax-only -x c - > /dev/null 2>&1; then out="$out/yes"; else out="$out/no"; fi
    done
    printf '%s' "${out#/}"
}
bad=0
while IFS=$'\t' read -r form clang gcc accepted iso note; do
    if [[ $form == //* ]]; then
        [ $write = 1 ] && printf '%s\n' "$form${clang:+	$clang}"
        continue
    fi
    c=$(ask "${1:-clang}" "$form"); g=$(ask "${2:-gcc}" "$form")
    if [ $write = 1 ]; then
        printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$form" "$c" "$g" "$accepted" "$iso" "$note"
    elif [ "$c $g" != "$clang $gcc" ]; then
        echo "$form: clang $c, gcc $g, not $clang and $gcc"; bad=$((bad + 1))
    fi
done < constants.tsv
[ $write = 1 ] && exit 0
"${1:-clang}" --version | head -1; "${2:-gcc}" --version | head -1
echo "$bad forms answer in another way"
[ "$bad" = 0 ]
