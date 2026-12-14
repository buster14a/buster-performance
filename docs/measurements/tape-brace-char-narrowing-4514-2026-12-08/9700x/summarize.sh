#!/usr/bin/env bash
# summarize.sh RESULTS.TSV: per input, the median task-clock of base and head (ms), the median of each pair's head/base
# ratio with its quartiles (nearest rank), and the mean instructions' change. Rows: input, tree, pair, exit, task-clock (ms),
# cycles, instructions (measure.sh's).
set -euo pipefail
export LC_ALL=C
median() { sort -g | awk '{v[NR]=$1} END{if (NR % 2) print v[(NR+1)/2]; else print (v[NR/2]+v[NR/2+1])/2}'; }
quartile() { sort -g | awk -v q="$1" '{v[NR]=$1} END{i=int(NR*q); i+=(i<NR*q); print v[i]}'; }
printf 'input\tpairs\tbase ms\thead ms\tpaired head/base-1 (median, IQR)\tinstructions head/base-1\n'
for name in $(cut -f1 "$1" | awk '!seen[$0]++'); do
    rows=$(awk -F'\t' -v n="$name" '$1==n' "$1")
    base=$(awk -F'\t' '$2=="base"{print $5}' <<< "$rows" | median)
    head=$(awk -F'\t' '$2=="head"{print $5}' <<< "$rows" | median)
    ratios=$(awk -F'\t' '{t[$3,$2]=$5} $2=="head"{p[$3]=1} END{for (i in p) if (t[i,"base"] != "") print t[i,"head"]/t[i,"base"]-1}' <<< "$rows")
    pairs=$(wc -l <<< "$ratios")
    instructions=$(awk -F'\t' '{s[$2]+=$7; n[$2]+=1} END{printf "%+.3f%%", 100*(s["head"]/n["head"])/(s["base"]/n["base"])-100}' <<< "$rows")
    printf '%s\t%s\t%.2f\t%.2f\t%+.1f%% (%+.1f%% .. %+.1f%%)\t%s\n' "$name" "$pairs" "$base" "$head" \
        "$(median <<< "$ratios" | awk '{print 100*$1}')" "$(quartile 0.25 <<< "$ratios" | awk '{print 100*$1}')" "$(quartile 0.75 <<< "$ratios" | awk '{print 100*$1}')" "$instructions"
done
