#!/bin/bash
# profile.sh PROGRAM CONFIG...: one lock hold; one run of each configuration's build of PROGRAM under
# perf record -e cycles:u on CPU 2, its top symbols, and the annotation of the hottest symbols named in $SYMBOLS.
set -uo pipefail
. "$(dirname "$0")/common.sh"
program=$1
shift
inner()
{
    snapshot before
    for c in $CONFIGS; do
        case $program in
            musl) cmd="$W/bin/bench-$c 1"; dir=$W ;;
            *) cmd="$W/bin/lua-$c lua/$program.lua"; dir=$O/scripts ;;
        esac
        (cd $dir && perf record -q -e cycles:u -o $out/$c.data -- taskset -c 2 $cmd > /dev/null 2>&1)
        perf report -q -i $out/$c.data --stdio --sort symbol 2>/dev/null | head -40 > $out/$c.top
        for s in $SYMBOLS; do
            perf annotate -i $out/$c.data --stdio -s $s 2>/dev/null > $out/$c.$s.annotate
        done
    done
    snapshot after
}
export -f inner snapshot
out=$W/results/profile/$program
mkdir -p $out
CONFIGS="$*"
export W O CONFIGS program out SYMBOLS
$LOCK timeout -k 15 600 bash -c inner > $out/hold.log 2>&1
