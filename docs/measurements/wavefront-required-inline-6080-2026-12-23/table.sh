#!/bin/bash
# table.sh RAW: the ratios of head to base by placement, and the exact counts, from run2.sh's output.
cd "$1" || exit 1
echo "corpus	run	copies	$(printf 'p%s\t' 0 528 1056 1584 2112 2640 3168 3696)mean"
row() # CORPUS LABEL COPIES DIR...
{
    local c=$1 label=$2 n=$3 out="" all=""; shift 3
    for p in 0 528 1056 1584 2112 2640 3168 3696; do
        for d in "$@"; do
            [ -f $d/$c-p$p.txt ] || continue
            v=$(grep -A2 '^copies' $d/$c-p$p.txt | grep '^  head' | sed 's/.*to base: after itself \([0-9.]*\).*/\1/')
            out="$out$v	"; all="$all $v"
        done
    done
    echo "$c	$label	$n	$out$(echo $all | tr ' ' '\n' | awk '{s+=$1} END {printf "%.4f", s/NR}')"
}
row sqlite3 s1 1 s1; row sqlite3 s1c4 4 s1c4; row lua s1 1 s1; row radbin s1 1 s1; row raddbg "s1 and s1x" 1 s1 s1x
echo; echo "corpus	build	instructions:u	cycles:u	instructions:k	cycles:k"
for f in s1/*.count s1c4/*.count; do
    echo "$(basename $f .count | tr - '\t')	$(grep -v '^#' $f | grep . | cut -d, -f1 | tr '\n' '\t')$(dirname $f)"
done
