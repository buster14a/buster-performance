#!/bin/bash
# Per group and variant, from ab.sh's files: the decoder's totals over the size classes, the median of the turns.
#   table.sh TAG VARIANT...
cd $(dirname $0)/../results || exit 1
tag=$1; shift
for v in "$@"; do
    for f in $tag-$v-*.tsv; do
        awk -F'\t' -v v=$v '$1 == "time" && ($4 == "inflate.c" || $4 == "zlib") { k = $2 "\t" $4; out[k] += $6; cy[k] += $7; ins[k] += $8; br[k] += $9; miss[k] += $10; ns[k] += $11 }
            $1 == "time" && $3 == "all" { printf "part\t%s\t%s\t%s\t%d\t%d\t%d\n", v, $2, $4, $5, $7, $8 }
            $1 == "symbols" { sym[$2] = $4 + $6 + $10; matches[$2] = $6 }
            END { for (k in out) { split(k, a, "\t"); printf "total\t%s\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n", v, a[1], a[2], out[k], cy[k], ins[k], miss[k], ns[k], sym[a[1]], matches[a[1]] } }' $f
    done
done | sort | awk -F'\t' '
    function med(arr, n,    i, j, t) { for (i = 1; i <= n; i++) for (j = i + 1; j <= n; j++) if (arr[j] < arr[i]) { t = arr[i]; arr[i] = arr[j]; arr[j] = t } return arr[int((n + 1) / 2)] }
    $1 == "total" { k = $2 "\t" $3 "\t" $4; n[k]++; cy[k, n[k]] = $6; ins[k, n[k]] = $7; miss[k, n[k]] = $8; ns[k, n[k]] = $9; out[k] = $5; sym[k] = $10; mat[k] = $11 }
    $1 == "part" { k = $2 "\t" $3 "\t" $4; pn[k]++; pcy[k, pn[k]] = $6; pins[k, pn[k]] = $7; pcount[k] = $5 }
    END {
        print "variant\tgroup\tdecoder\tMB/s\tcycles/byte\tinsns/byte\tcycles/symbol\tmisses/symbol\tcycles\tns"
        for (k in n) { for (i = 1; i <= n[k]; i++) { a[i] = cy[k, i]; b[i] = ins[k, i]; c[i] = miss[k, i]; d[i] = ns[k, i] } C = med(a, n[k]); I = med(b, n[k]); M = med(c, n[k]); N = med(d, n[k])
            printf "%s\t%.0f\t%.2f\t%.2f\t%.1f\t%.3f\t%d\t%d\n", k, out[k] / N * 1000, C / out[k], I / out[k], C / sym[k], M / sym[k], C, N }
        print "variant\tgroup\tpart\tblocks\tcycles\tcycles/block\tinsns/block"
        for (k in pn) { for (i = 1; i <= pn[k]; i++) { a[i] = pcy[k, i]; b[i] = pins[k, i] } C = med(a, pn[k]); I = med(b, pn[k]); printf "%s\t%d\t%d\t%.0f\t%.0f\n", k, pcount[k], C, C / pcount[k], I / pcount[k] }
    }' | sort -t$'\t' -k2,2 -k3,3 -k1,1
