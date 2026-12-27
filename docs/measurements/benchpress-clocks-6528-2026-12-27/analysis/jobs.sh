#!/usr/bin/env bash
# Optional public cross-check only. Run after the last in-window job ends.
# Only completed jobs for this runner label in the nightly dispatches.
set -euo pipefail
export LC_ALL=C
repo=repos/buster14a/buster/actions
file=$1
runs=$2
gh api --paginate "$repo/workflows/9700x.yml/runs?event=workflow_dispatch&created=2026-12-27..2026-12-28&per_page=100" \
    --jq '.workflow_runs[] | select(.head_branch|startswith("nightly/")) | [.id,.created_at,.status,.conclusion] | @tsv' \
    | sort -t $'\t' -k2,2 >"$runs"
{
    printf 'run\tjob\tstart_s\tend_s\tresult\n'
    while read -r run stamp state result; do
        [[ "$run" =~ ^[0-9]+$ ]]
        [[ "$stamp" > "2026-12-27T15:00:00Z" && "$stamp" < "2026-12-28T14:51:00Z" ]] || continue
        gh api --paginate "$repo/runs/$run/jobs?filter=all&per_page=100" \
            --jq '.jobs[] | select((.labels|index("ryzen-9700x")) and .started_at and .completed_at and .conclusion!="skipped") | [.run_id,.id,.started_at,.completed_at,.conclusion] | @tsv' \
            | while read -r id job begin end result; do
                printf '%s\t%s\t%s\t%s\t%s\n' "$id" "$job" "$(date -u -d "$begin" +%s)" "$(date -u -d "$end" +%s)" "$result"
            done
    done <"$runs" | sort -t $'\t' -k3,3n
} >"$file"
