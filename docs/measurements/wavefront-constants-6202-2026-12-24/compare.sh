#!/bin/bash
# cmpo.sh A B: counts and differences
for d in sqlite lua musl ctest rad values; do a=$(ls $1/$d/*.o 2>/dev/null | wc -l); b=$(ls $2/$d/*.o 2>/dev/null | wc -l); n=0; L=""; for f in $1/$d/*.o; do cmp -s $f $2/$d/${f##*/} || { n=$((n+1)); L="$L ${f##*/}"; }; done; echo "$d: $a and $b objects, $n differ:$L" | cut -c1-600; done
diff <(sort $1/refused 2>/dev/null) <(sort $2/refused 2>/dev/null)
