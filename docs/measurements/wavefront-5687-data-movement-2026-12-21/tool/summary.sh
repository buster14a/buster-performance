#!/usr/bin/env bash
# summary.sh: one line per traced unit from the reports (totals per text byte, fills, what the kernel zeroed and copied).
S=$(cd -- "$(dirname -- "$0")/.." && pwd)
printf 'unit\ttext_B\tinstructions\tloads\tstores\tload_B\tstore_B\tload_B_per_B\tstore_B_per_B\tuniq_rd_B\tuniq_wr_B\tlines\tl1_fills\tl2_fills\tl1_fill_B_per_B\tl2_fill_B_per_B\tzeroed_B\tdirtied_B\tzeroed_per_dirtied\tread_copy_B\twrite_copy_B\tcalls\tpushes\tstack_loads\tstack_stores\n'
for n in "$@"; do
    r=$S/out/$n.report.tsv
    src=$(cat "$S/out/$n.src")
    ins=$(awk '!/^#/{s+=$2} END{print s}' "$S/out/$n.stages")
    tot=$(awk -F'\t' '$1=="TOTAL"{print; exit}' "$r")
    z=$(awk -F'\t' '$1=="zeroed in all"{print $2}' "$r"); d=$(awk -F'\t' '$1=="user lines dirtied x 64"{print $2}' "$r")
    rc=$(awk -F'\t' '$1 ~ /^read\(\) copies/{print $2}' "$r"); wc=$(awk -F'\t' '$1=="write() copies"{print $2}' "$r")
    k=$(awk '!/^#/{c+=$2+$3; p+=$5} END{print c"\t"p}' "$S/out/$n.kinds")
    st=$(awk '$3==1{l+=$5; s+=$7} END{print l"\t"s}' "$S/out/$n.rtns")
    echo "$tot" | awk -F'\t' -v n="$n" -v src="$src" -v ins="$ins" -v z="$z" -v d="$d" -v rc="$rc" -v wc="$wc" -v k="$k" -v st="$st" '{printf "%s\t%d\t%d\t%d\t%d\t%d\t%d\t%.2f\t%.2f\t%d\t%d\t%d\t%d\t%d\t%.2f\t%.2f\t%d\t%d\t%.2f\t%d\t%d\t%s\t%s\n", n, src, ins, $2, $4, $3, $5, $3/src, $5/src, $8, $9, $12, $17, $18, $17*64/src, $18*64/src, z, d, z/d, rc, wc, k, st}'
done
