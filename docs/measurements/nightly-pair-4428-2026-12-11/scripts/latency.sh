#!/bin/bash
# latency.sh OUT: the last 100 completed 9700x.yml runs of each event (merge_group, pull_request), and the p50/p95 of
# (updated_at - created_at) over the successful first attempts. As run on 11 Dec 2026 at about 09:45 UTC.
set -euo pipefail
out=${1:?}
mkdir -p "$out"
for ev in merge_group pull_request; do
    gh api "repos/buster14a/buster/actions/workflows/9700x.yml/runs?event=$ev&status=completed&per_page=100" \
        --jq '.workflow_runs[] | [.id, .conclusion, .created_at, .run_started_at, .updated_at, .run_attempt] | @tsv' > "$out/runs-$ev.tsv"
    awk -F'\t' '{ n[$2]++ } END { for (k in n) printf "%s %d\n", k, n[k] }' "$out/runs-$ev.tsv"
    while IFS=$'\t' read -r id conclusion created started updated attempt; do
        if [ "$conclusion" = success ] && [ "$attempt" = 1 ]; then
            echo $(( $(date -u -d "$updated" +%s) - $(date -u -d "$created" +%s) ))
        fi
    done < "$out/runs-$ev.tsv" | sort -n | awk -v ev="$ev" '{ a[NR] = $1 } END { i95 = int(NR * 0.95 + 0.999); printf "%s success first-attempt n=%d p50=%d p95=%d min=%d max=%d\n", ev, NR, a[int((NR + 1) / 2)], a[i95], a[1], a[NR] }'
done
