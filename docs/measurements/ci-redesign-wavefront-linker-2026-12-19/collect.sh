#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# Read-only collection of buster14a/buster workflow runs (one workflow, one
# creation window), every attempt's jobs (filter=all) and each completed run's
# artifact listing. Raw responses stay under RAW/TAG; nothing writes to GitHub.
#
#   collect.sh RAW WORKFLOW EVENTS CREATED TAG
#
# EVENTS is empty for all events or an API event filter; CREATED is the API's
# created filter (A..B or >=A). Re-running skips saved responses.
set -euo pipefail
raw=${1:?RAW}; workflow=${2:?WORKFLOW}; events=${3:-}; created=${4:?CREATED}; tag=${5:?TAG}
repository=buster14a/buster
directory="$raw/$tag"
mkdir -p "$directory/jobs" "$directory/artifacts"
api() {
    local endpoint=$1 destination=$2 attempt
    for attempt in 1 2 3 4; do
        if timeout 60 gh api "$endpoint" > "$destination.part" 2> /dev/null && jq -e 'type == "object"' "$destination.part" > /dev/null; then
            mv "$destination.part" "$destination"; return 0
        fi
        sleep $((attempt * 2))
    done
    rm -f "$destination.part"; echo "collect: failed $endpoint" >&2; return 1
}
export -f api; export repository directory
list="$directory/runs-$workflow.json"
: > "$list.jsonl"
page=1
while :; do
    endpoint="repos/$repository/actions/workflows/$workflow/runs?created=$created&per_page=100&page=$page"
    if [[ -n "$events" ]]; then endpoint="$endpoint&event=$events"; fi
    api "$endpoint" "$directory/page.json"
    jq -c '.workflow_runs[]' "$directory/page.json" >> "$list.jsonl"
    count=$(jq '.workflow_runs | length' "$directory/page.json")
    have=$(wc -l < "$list.jsonl")
    if (( count < 100 || page >= 20 )); then break; fi
    page=$((page + 1))
done
rm -f "$directory/page.json"
jq -s 'sort_by(.created_at)' "$list.jsonl" > "$list"
rm -f "$list.jsonl"
expand() {
    local run=$1 page total have
    if [[ ! -s "$directory/jobs/$run.json" ]]; then
        : > "$directory/jobs/$run.jsonl"; page=1; total=0
        while :; do
            api "repos/$repository/actions/runs/$run/jobs?filter=all&per_page=100&page=$page" "$directory/jobs/$run.page" || return 0
            jq -c '.jobs[]' "$directory/jobs/$run.page" >> "$directory/jobs/$run.jsonl"
            total=$(jq '.total_count' "$directory/jobs/$run.page")
            have=$(wc -l < "$directory/jobs/$run.jsonl")
            if (( have >= total || page >= 20 )); then break; fi
            page=$((page + 1))
        done
        jq -s --argjson total "$total" '{total_count: $total, jobs: .}' "$directory/jobs/$run.jsonl" > "$directory/jobs/$run.json"
        rm -f "$directory/jobs/$run.jsonl" "$directory/jobs/$run.page"
    fi
    if [[ ! -s "$directory/artifacts/$run.json" ]]; then
        : > "$directory/artifacts/$run.jsonl"; page=1; total=0
        while :; do
            api "repos/$repository/actions/runs/$run/artifacts?per_page=100&page=$page" "$directory/artifacts/$run.page" || return 0
            jq -c '.artifacts[]' "$directory/artifacts/$run.page" >> "$directory/artifacts/$run.jsonl"
            total=$(jq '.total_count' "$directory/artifacts/$run.page")
            have=$(wc -l < "$directory/artifacts/$run.jsonl")
            if (( have >= total || page >= 20 )); then break; fi
            page=$((page + 1))
        done
        jq -s --argjson total "$total" '{total_count: $total, artifacts: .}' "$directory/artifacts/$run.jsonl" > "$directory/artifacts/$run.json"
        rm -f "$directory/artifacts/$run.jsonl" "$directory/artifacts/$run.page"
    fi
}
export -f expand
jq -r '.[] | select(.status == "completed") | .id' "$list" | xargs -r -P 6 -I{} bash -c 'expand "$@"' _ {}
printf 'collected %s: %s runs\n' "$tag" "$(jq length "$list")"
