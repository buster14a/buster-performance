#!/bin/bash
# faults.sh KIND: the new cells of both matrices through each planted fault of KIND (cc or opt), one line a fault with the number of cells that catch it
args=(); while read -r l; do args+=("$l"); done < <(grep -- "-$1=" $S/t/plants.txt)
for m in into convert; do python3 $S/tools/semacells.py $S/bin/wf_sema-O $S/O/tests/wavefront/sema $m new "clang=clang -std=gnu17 -O0" "none=$S/bin/O/wf-$1$([ $1 = opt ] && echo ' -O2')" "${args[@]}" > $S/t/faults-$1-$m.txt 2>&1; done
grep -h '^caught' $S/t/faults-$1-into.txt | while read -r l; do n=$(echo "$l" | sed 's/caught \([^:]*\):.*/\1/'); echo "into $l" | cut -c1-150; grep "^caught $n:" $S/t/faults-$1-convert.txt | sed 's/^/convert /' | cut -c1-150; done
