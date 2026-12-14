#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# Every run of cancel-destroyed-queue.yml (added by #4541) and what its sweep
# did, from its one job's log line "Cancelled N invalidated candidate runs;
# M cancels failed":
#
#   cancels.sh > cancels.tsv
#
# Columns: run created_at conclusion cancelled failed. A run skipped because
# the candidate merged has no sweep ("-").
set -euo pipefail
repository=buster14a/buster
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
: > "$work/runs.jsonl"
page=1
while :; do
    gh api "repos/$repository/actions/workflows/cancel-destroyed-queue.yml/runs?per_page=100&page=$page" > "$work/page.json"
    jq -c '.workflow_runs[]' "$work/page.json" >> "$work/runs.jsonl"
    (( $(jq '.workflow_runs | length' "$work/page.json") == 100 )) || break
    page=$((page + 1))
done
printf 'run\tcreated_at\tconclusion\tcancelled\tfailed\n'
jq -r '[.id, .created_at, (.conclusion // .status)] | @tsv' "$work/runs.jsonl" | sort -k2 | while IFS=$'\t' read -r run created conclusion; do
    cancelled=- failed=-
    if [[ "$conclusion" == success || "$conclusion" == failure ]]; then
        job=$(gh api "repos/$repository/actions/runs/$run/jobs" --jq '.jobs[0].id' 2> /dev/null || true)
        if [[ -n "$job" ]] && gh api "repos/$repository/actions/jobs/$job/logs" > "$work/job.log" 2> /dev/null; then
            line=$(grep -o 'Cancelled [0-9]* invalidated candidate runs; [0-9]* cancels failed' "$work/job.log" | tail -n 1 || true)
            if [[ -n "$line" ]]; then
                cancelled=$(sed -E 's/^Cancelled ([0-9]+) .*/\1/' <<< "$line")
                failed=$(sed -E 's/.*; ([0-9]+) cancels failed/\1/' <<< "$line")
            else
                cancelled=unread failed=unread
            fi
        fi
    fi
    printf '%s\t%s\t%s\t%s\t%s\n' "$run" "$created" "$conclusion" "$cancelled" "$failed"
done
