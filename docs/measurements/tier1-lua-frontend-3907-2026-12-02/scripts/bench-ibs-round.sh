#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ./settings.sh
for order in 0 5 11 24; do
    ./bench-ibs.sh calls "$order" 3 base ppnop tail18
    ./bench-ibs.sh arithmetic "$order" 3 base rmxp idivsame
done
perf report -D -i ibs/calls/o0/r0-base.data | awk '
    /^ibs_fetch_ctl:|^IbsFetchLinAd:|PERF_RECORD_MMAP2.*exe\/lua-/ {if (++lines <= 12) print}
' > ibs/decode-example.txt
find ibs -name '*.data' -print0 | sort -z | xargs -0 ./ibs-to-tsv.sh > ibs/counts.txt
