#!/usr/bin/env bash
# ips.sh OUTDIR ARM PERIOD SECONDS ROW...: precise samples of user cycles by address
D=/dev/shm/claude-wf0c-next; O=$D/$1; ARM=$2; P=$3; S=$4; shift 4; mkdir -p $O $D/out; cd $D/out
for r in "$@"; do n=${r/:/_}; perf record -q -a -C 2 -e cycles:pp -c $P -o $O/$n.data -- env COLD_NO_COUNTERS=1 ../tools/cold ../args $S 100000 2 $r $ARM=$D/bin/$ARM > $O/$n.runs 2> $O/$n.err; done
for r in "$@"; do n=${r/:/_}; (perf script -i $O/$n.data -F comm,ip 2>> $O/$n.err | awk -v a="$ARM" '$1==a || $1=="'"$ARM"'" {c[$2]++} END {for (i in c) print c[i], i}' | sort -rn > $O/$n.ips) & done; wait; rm -f $O/*.data
