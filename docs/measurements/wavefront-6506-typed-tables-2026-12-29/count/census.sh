#!/bin/bash
# Count per-visit tokens from the parent probe. The same initializer may cross tiles.
set -euo pipefail
export LC_ALL=C
cd "${WORK:?set WORK}/offline"
printf 'unit\tname\tvisits\ttokens\tint\tident\tint64\tstr\tbraces\traw_bytes\trelocs\twalks\tscalars\tburst_tokens\tflat_tokens\tflat2d_tokens\tint_array_tokens\tfixed_rows\tor_rows\tshapes\tfields\tstride\n'
for u in raddbg_main radbin_main lnk; do
    f=tableprobe-$u.log
    cmp "parent-$u.o" "tableprobe-$u.o"
    awk -v u="$u" '
        function add(k,  i) {
            visits[k]++
            for (i=4;i<=21;i++) if (i!=5) totals[k,i]+=$i
            if ($22>fields[k]) fields[k]=$22
            if ($23>stride[k]) stride[k]=$23
        }
        $1=="TAB" {
            if (NF!=23) exit 1
            add($2)
            add("*")
        }
        END {
            if (!visits["*"]) exit 1
            for (k in visits) {
                printf "%s\t%s\t%d",u,k,visits[k]
                for(i=4;i<=21;i++) if(i!=5) printf "\t%d",totals[k,i]
                if(k=="*") printf "\t-\t-\n"
                else printf "\t%d\t%d\n",fields[k],stride[k]
            }
        }
    ' "$f" |sort -k4,4nr -k2,2
done
