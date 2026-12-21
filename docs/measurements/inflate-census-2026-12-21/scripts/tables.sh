#!/bin/bash
# The README's tables from results/census.tsv: tables.sh results/census.tsv
awk -F'\t' '
$1 == "group" { g = $2; groups[++n] = g; in_bytes[g] = $6; out[g] = $8; streams[g] = $4 }
$1 == "blocks" { fixed[g] = $6; dynamic[g] = $8 }
$1 == "symbols" { lit[g] = $4; mat[g] = $6; mbytes[g] = $8; ends[g] = $10 }
$1 == "runs" { runs0[g] = $4; runs12[g] = $6 + $8; runs3[g] = $10 + $12 + $14 + $16 }
$1 == "lengths" { short[g] = $4 + $6 + $8 + $10 + $12; longm[g] = $14 + $16 }
$1 == "distances" { near[g] = $4 + $6 }
$1 == "long" { longcodes[g] = $4 + $6 + $8 }
$1 == "lookups" { steps[g] = $4; look[g] = $6; pairs[g] = $8; whole[g] = $12; splitm[g] = $14; look2[g] = $16 }
$1 == "time" && $3 != "all" { k = g SUBSEP $4; for (i = 0; i < 5; i++) t[k, i] += $(7 + i); ck = g SUBSEP $3 SUBSEP $4; cs[ck] = $5; cb[ck] = $6; cc[ck] = $7; ci[ck] = $8; cm[ck] = $10; cn[ck] = $11 }
$1 == "time" && $3 == "all" { part[g, $4] = $7; parti[g, $4] = $8 }
END {
    print "## streams"; print "group\tstreams\tin\tout\tratio\tfixed\tdynamic\tout/block\tliterals\tmatches\tout/symbol\tmatch_len\truns0%\truns1-2%\truns3+%\tdist<16%\tlen>32%\tlong_codes"
    for (j = 1; j <= n; j++) { g = groups[j]; sy = lit[g] + mat[g]; r = runs0[g] + runs12[g] + runs3[g]
        printf "%s\t%d\t%d\t%d\t%.2f\t%d\t%d\t%.0f\t%d\t%d\t%.2f\t%.2f\t%.1f\t%.1f\t%.1f\t%.1f\t%.1f\t%d\n", g, streams[g], in_bytes[g], out[g], out[g] / in_bytes[g], fixed[g], dynamic[g], out[g] / (fixed[g] + dynamic[g]), lit[g], mat[g], out[g] / sy, mbytes[g] / mat[g], 100 * runs0[g] / r, 100 * runs12[g] / r, 100 * runs3[g] / r, 100 * near[g] / mat[g], 100 * longm[g] / mat[g], longcodes[g] }
    print "## decoders"; print "group\tdecoder\tMB/s\tcycles/byte\tinsns/byte\tIPC\tcycles/symbol\tinsns/symbol\tmisses/symbol\tmisses/match\tGHz"
    for (j = 1; j <= n; j++) { g = groups[j]; sy = lit[g] + mat[g]
        for (d = 0; d < 2; d++) { w = d ? "zlib" : "inflate.c"; k = g SUBSEP w
            printf "%s\t%s\t%.0f\t%.2f\t%.2f\t%.2f\t%.1f\t%.1f\t%.3f\t%.2f\t%.2f\n", g, w, out[g] / t[k, 4] * 1000, t[k, 0] / out[g], t[k, 1] / out[g], t[k, 1] / t[k, 0], t[k, 0] / sy, t[k, 1] / sy, t[k, 3] / sy, t[k, 3] / mat[g], t[k, 0] / t[k, 4] } }
    print "## parts of inflate.c"; print "group\tcycles\tbuilds\tbuilds%\tcycles/dynamic block\tinsns/dynamic block\tadler32\tadler32%\tmisses\tmisses x25.6 %\tmisses x35 %"
    for (j = 1; j <= n; j++) { g = groups[j]; k = g SUBSEP "inflate.c"
        printf "%s\t%d\t%d\t%.1f\t%.0f\t%.0f\t%d\t%.1f\t%d\t%.0f\t%.0f\n", g, t[k, 0], part[g, "builds"], 100 * part[g, "builds"] / t[k, 0], part[g, "builds"] / dynamic[g], parti[g, "builds"] / dynamic[g], part[g, "adler32"], 100 * part[g, "adler32"] / t[k, 0], t[k, 3], 100 * t[k, 3] * 25.6 / t[k, 0], 100 * t[k, 3] * 35 / t[k, 0] }
    print "## lookups"; print "group\tsteps\tlookups: inflate.c\ttwo-literal table\tratio\tpairs\twhole matches\tsplit matches\twhole%"
    for (j = 1; j <= n; j++) { g = groups[j]
        printf "%s\t%d\t%d\t%d\t%.3f\t%d\t%d\t%d\t%.1f\n", g, steps[g], look[g], look2[g], look2[g] / look[g], pairs[g], whole[g], splitm[g], 100 * whole[g] / mat[g] }
    print "## by output size"; print "group\tclass\tstreams\tout\tinflate.c cycles/byte\tzlib cycles/byte\tinflate.c/zlib\tinflate.c insns/byte\tzlib insns/byte\tinflate.c cycles/stream"
    for (j = 1; j <= n; j++) { g = groups[j]
        for (c = 0; c < 4; c++) { cl = c == 0 ? "under-4K" : c == 1 ? "4K-64K" : c == 2 ? "64K-1M" : "1M-up"; a = g SUBSEP cl SUBSEP "inflate.c"; z = g SUBSEP cl SUBSEP "zlib"
            if (a in cs) printf "%s\t%s\t%d\t%d\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%.0f\n", g, cl, cs[a], cb[a], cc[a] / cb[a], cc[z] / cb[z], cc[a] / cc[z], ci[a] / cb[a], ci[z] / cb[z], cc[a] / cs[a] } }
}' "$1"
