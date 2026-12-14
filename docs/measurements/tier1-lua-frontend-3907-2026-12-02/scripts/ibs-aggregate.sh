#!/usr/bin/env bash
set -euo pipefail
# Run from the measurement directory. The load bias is confirmed in decode-example.txt.
printf 'workload\torder\tvariant\tround\tscope\tfetches\tcompleted\tic_misses\toc_misses\tmean_latency\n'
for file in ibs/*/o*/*.data.tsv.gz; do
    IFS=/ read -r _ workload order file_name <<< "$file"
    order=${order#o}
    tag=${file_name%.data.tsv.gz}
    variant=${tag#*-}
    round=${tag%%-*}
    if [[ $workload == calls ]]; then
        start=luaD_precall end=ccall
    else
        start=.Lbuster.17.2203 end=.Lbuster.17.2247
    fi
    bounds=$(awk -v order="$order" -v variant="$variant" -v start="$start" -v end="$end" '
        $1==order && $2==variant && $4==start {first=$5}
        $1==order && $2==variant && $4==end {last=$5}
        END {if (first=="" || last=="") exit 1; print first, last}
    ' labels.tsv)
    read -r first last <<< "$bounds"
    gzip -dc "$file" | awk -v first="$((16#$first))" -v last="$((16#$last))" \
        -v workload="$workload" -v order="$order" -v variant="$variant" -v round="$round" '
        function hex(text,    value,i) {
            for (i=1;i<=length(text);i++) value=16*value+index("0123456789abcdef",substr(tolower(text),i,1))-1
            return value
        }
        BEGIN { OFS="\t"; bias=hex("555555554000") }
        {
            addr=hex($1)-bias
            site=(addr >= first && addr < last)
            n[site]++
            completed[site]+=$2 == 1
            ic[site]+=$3 == 1
            oc[site]+=$4 == 1
            latency[site]+=$7
        }
        END {
            for (s=0;s<2;s++) print workload, order, variant, round, (s?"site":"other"), n[s]+0, completed[s]+0, ic[s]+0, oc[s]+0, (n[s]?latency[s]/n[s]:0)
        }
    '
done
