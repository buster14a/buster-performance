#!/bin/bash
# Links ours.o with the other half in every way and runs it. usage: run.sh OURS.o MANY.o BUSTER_LD WORK
# A row: compiler, optimization, which half is first on the link line (its copy of what both have is the one kept), how the
# other half is compiled and linked (pie: the compiler's default; no-pie: compiled
# -fno-pie and linked -no-pie; mixed: compiled as for a PIE and linked -no-pie), linker, the checks' result, the noexcept
# case's exit status (7 is right: its terminate handler ran), and many.o's result.
here=$(cd "$(dirname "$0")" && pwd)
export here OURS=$1 MANY=$2 BUSTER_LD=$3 WORK=$4
mkdir -p "$WORK"
one()
{
    local cc=$1 opt=$2 kind=$3 linker=$4 first=$5 id=$1$2$3$4$5 compile= link= ld out status many
    case $linker in
        ld) ld=-fuse-ld=bfd ;;
        lld) ld=-fuse-ld=lld ;;
        buster-ld) ld=--ld-path=$BUSTER_LD ;;
    esac
    [ "$kind" = no-pie ] && compile=-fno-pie
    [ "$kind" != pie ] && link=-no-pie
    # clang++ drives every link but g++'s own with GNU ld: g++ takes no linker by path.
    local driver=clang++
    [ "$linker" = ld ] && driver=$cc
    $cc -std=c++17 $opt $compile -c "$here/theirs.cpp" -o "$WORK/$id.o" && $cc -std=c++17 $opt $compile -c "$here/many.cpp" -o "$WORK/$id.many.o" || return
    local halves=("$WORK/$id.o" "$OURS")
    [ "$first" = ours ] && halves=("$OURS" "$WORK/$id.o")
    if $driver $link $ld "${halves[@]}" -o "$WORK/$id" 2> "$WORK/$id.log"; then
        out=$("$WORK/$id" 2>&1)
        status=$?
        [ $status -gt 128 ] && out="killed by signal $((status - 128))"
        out=$(tail -1 <<< "$out")
        "$WORK/$id" x > /dev/null 2>&1
        status=$?
    else
        out="link refused: $(grep -oE 'unrelocatable[^:]*: [^ ]*|undefined[^:]*' "$WORK/$id.log" | head -1)"
        status=-
    fi
    halves=("$WORK/$id.many.o" "$MANY")
    [ "$first" = ours ] && halves=("$MANY" "$WORK/$id.many.o")
    if $driver $link $ld "${halves[@]}" -o "$WORK/$id.many" 2> "$WORK/$id.many.log"; then
        many=$("$WORK/$id.many" 2>&1 | tail -1)
    else
        many="link refused"
    fi
    printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$cc" "$opt" "$kind" "$linker" "$first" "$out" "$status" "$many"
    rm -f "$WORK/$id" "$WORK/$id.many" "$WORK/$id.o" "$WORK/$id.many.o"
}
export -f one
printf 'compiler\toptimization\tkind\tlinker\tfirst\tchecks\tnoexcept_exit\t70000_groups\n'
for cc in clang++ g++; do for opt in -O0 -O2; do for kind in pie mixed no-pie; do for linker in ld lld buster-ld; do for first in theirs ours; do
    echo "$cc $opt $kind $linker $first"
done; done; done; done; done | xargs -P "$(nproc)" -L 1 bash -c 'one $0 $1 $2 $3 $4' | sort
