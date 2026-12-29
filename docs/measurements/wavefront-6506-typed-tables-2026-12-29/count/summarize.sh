#!/bin/bash
set -euo pipefail
arm=$1
n=$2
echo -n "$arm $n "
if [[ ${COUNTERS:-assembly} = trace ]]; then
    printf 'trace lines %s\n' "$(wc -l < "$D/$arm-$n.log")"
elif [[ ${COUNTERS:-assembly} = work ]]; then
    awk '
        /^WORK\t/ {
            lines++
            for (i=2;i<=NF;i++) {
                split($i, pair, "=")
                sum[pair[1]]+=pair[2]
            }
        }
        END {
            if (!lines) exit 1
            print "invocations",lines
            for (k in sum) print k, sum[k]
        }
    ' "$D/$arm-$n.log" |sort > "$D/$arm-$n.work"
    grep '^invocations ' "$D/$arm-$n.work"
else
    od -v -An -tu8 -w8 "$D/$arm-$n.bin" | awk '$1>0 {print NR-1,$1}' > "$D/$arm-$n.out"
    awk '
        NR==FNR {uses[$1]=$2;next}
        ($1 in uses) {
            for(i=3;i<=8;i++) v[$2,i]+=uses[$1]*$i
            op[$2]+=uses[$1]*$3
            total+=uses[$1]*$3
        }
        END {
            if (!total) exit 1
            for(f in op) print f, op[f], v[f,4], v[f,5], v[f,6], v[f,8]
            print "TOTAL", total
        }
    ' "$D/$arm-$n.out" "$D/$arm.map" | sort -k2,2nr > "$D/$arm-$n.hist"
    grep '^TOTAL ' "$D/$arm-$n.hist"
fi
