#!/usr/bin/env bash
# ibs2tsv.sh DATA...: each IBS fetch perf.data to DATA.tsv: address, IcMiss, FetchOcMiss, L2Miss, L1TlbMiss, Lat, for
# samples of speedtest1's own text (ASLR off: 0x555555554000 + file address).
for f in "$@"; do
    perf report -D -i $f 2>/dev/null | awk '
        /^ibs_fetch_ctl:/ { ic = oc = l2 = tlb = lat = -1; for (i = 1; i <= NF; i++) { if ($i == "IcMiss") ic = $(i + 1); if ($i == "FetchOcMiss") oc = $(i + 1); if ($i == "L2Miss") l2 = $(i + 1); if ($i == "L1TlbMiss") tlb = $(i + 1); if ($i == "Lat") lat = $(i + 1) } }
        /^IbsFetchLinAd:/ { a = $2 }
        /PERF_RECORD_SAMPLE/ { if (a != "" && substr(a, 1, 8) == "00005555") print a "\t" ic "\t" oc "\t" l2 "\t" tlb "\t" lat; a = "" }' > $f.tsv
    echo "$f $(wc -l < $f.tsv)"
done
