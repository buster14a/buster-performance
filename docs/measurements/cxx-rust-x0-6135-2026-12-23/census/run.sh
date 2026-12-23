#!/bin/bash
# The counts of buster#6135, one line a unit and kind, in counts.tsv. usage: X0=corpus run.sh [UNIT...]
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/../corpus/flags.sh"
export X0 here
count()
{
    . "$here/../corpus/flags.sh"
    local kind=$1 unit=$2 src flags
    src=$(x0_src "$unit")
    flags=$(x0_flags "$unit")
    case $kind in
        tokens) clang++ $flags -E -P "$src" ;;
        bodies-object) clang++ $flags -O0 -gline-tables-only -S -emit-llvm -o - "$src" ;;
        bodies-check) clang++ $flags -femit-all-decls -O0 -gline-tables-only -S -emit-llvm -o - "$src" ;;
        trace) clang++ $flags -O0 -c -o /dev/null -ftime-trace=/dev/stdout -ftime-trace-granularity=0 "$src" ;;
        trace-headers) grep '^#include' "$src" | clang++ $flags -x c++ -O0 -c -o /dev/null -ftime-trace=/dev/stdout -ftime-trace-granularity=0 - ;;
        names) clang++ $flags -fsyntax-only -Xclang -ast-dump "$src" | grep -E '(Decl|Expr|Operator|Literal) 0x' ;;
        debug) clang++ $flags -O0 -g -fstandalone-debug -S -emit-llvm -o - "$src" ;;
        debug-complete) clang++ $flags -O0 -g -fno-standalone-debug -S -emit-llvm -o - "$src" ;;
    esac 2> /dev/null | python3 -I "$here/census.py" "$(echo "${kind%%-*}")" "$unit" | sed "s|^|$kind\t|"
}
export -f count
units=("$@")
[ ${#units[@]} -gt 0 ] || units=(containers regex ranges llvm)
for unit in "${units[@]}"; do
    for kind in tokens bodies-object bodies-check trace trace-headers names debug debug-complete; do echo "$kind $unit"; done
done | xargs -P "$(nproc)" -L 1 bash -c 'count "$0" "$1"' | sort
for unit in "${units[@]}"; do
    echo "preprocessor	$unit	$(clang++ $(x0_flags "$unit") -fsyntax-only -Xclang -print-stats "$(x0_src "$unit")" 2>&1 | grep -E 'directives found|macros expanded' | tr '\n' ' ')"
done
