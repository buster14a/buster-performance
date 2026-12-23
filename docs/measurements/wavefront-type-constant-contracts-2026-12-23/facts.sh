#!/bin/bash
# Asks clang and gcc for each line of facts.tsv again. usage: facts.sh [CLANG [GCC]]
cd "$(dirname "$0")" || exit 1
bad=0
while IFS=$'\t' read -r what clang gcc flags unit; do
    [[ $what == //* ]] && continue
    read -r -a options <<< "$flags"
    for one in "${1:-clang}=$clang" "${2:-gcc}=$gcc"; do
        [ "${one#*=}" = - ] && continue
        if printf '%s\n' "$unit" | "${one%%=*}" "${options[@]}" -fsyntax-only -x c - > /dev/null 2>&1; then got=ok; else got=refused; fi
        if [ "$got" != "${one#*=}" ]; then echo "${one%%=*}: $got, not ${one#*=}: $what"; bad=$((bad + 1)); fi
    done
done < facts.tsv
"${1:-clang}" --version | head -1; "${2:-gcc}" --version | head -1
echo "$bad of the statements don't hold"
[ "$bad" = 0 ]
