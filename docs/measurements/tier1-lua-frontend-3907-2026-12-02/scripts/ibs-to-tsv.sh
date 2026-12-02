#!/usr/bin/env bash
# Adapted from tier1-icache-layout-3894-2026-12-01/scripts/9700x/ibs2tsv.sh.
set -euo pipefail
for file in "$@"; do
    perf report -D -i "$file" | awk '
        /^ibs_fetch_ctl:/ {
            completed = ic = oc = l2 = tlb = lat = -1
            for (i = 1; i < NF; i++) {
                if ($i == "Comp" || $i == "FetchComp") completed = $(i+1)
                if ($i == "IcMiss") ic = $(i+1)
                if ($i == "FetchOcMiss") oc = $(i+1)
                if ($i == "L2Miss") l2 = $(i+1)
                if ($i == "L1TlbMiss") tlb = $(i+1)
                if ($i == "Lat") lat = $(i+1)
            }
        }
        /^IbsFetchLinAd:/ { address = $2 }
        /PERF_RECORD_SAMPLE/ {
            if (address ~ /^(0x)?00005555/) print address "\t" completed "\t" ic "\t" oc "\t" l2 "\t" tlb "\t" lat
            address = ""
        }
    ' | gzip -n > "$file.tsv.gz"
    printf '%s %s\n' "$file" "$(gzip -dc "$file.tsv.gz" | wc -l)"
done
