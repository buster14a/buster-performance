#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# buster#2042: how long CI jobs on the 9700X waited for its lock while the canary campaign ran, and whom they waited
# behind. Off the 9700X, with GitHub's API (gh). Every workflow run of buster14a/buster created from FROM to TO (UTC,
# ISO 8601) is listed; for each job that ran on the 9700X's runner, its log gives the started hook's line, the
# holder it waited behind (`buster-9700x: waiting for the machine, held by: ...`) and when it got the machine.
#   ci-queue.sh FROM TO OUTPUT_DIRECTORY
# Writes runs.jsonl, jobs.tsv (run, job, workflow, name, hook_start, has_machine, wait_s, holder) and the raw hook lines.
set -euo pipefail
export LC_ALL=C TZ=UTC
from=$1 to=$2 out=$3
repo=buster14a/buster
mkdir -p "$out/logs"
: > "$out/runs.jsonl"
page=1
while :; do
    got=$(gh api -X GET "repos/$repo/actions/runs" -f per_page=100 -f page="$page" -f created="$from..$to" \
        --jq '.workflow_runs[] | {id, path, event, created_at, conclusion}' | tee -a "$out/runs.jsonl" | wc -l)
    (( got == 100 )) || break
    page=$((page + 1))
done
printf 'run\tjob\tworkflow\tname\thook_start\thas_machine\twait_s\tholder\n' > "$out/jobs.tsv"
while read -r run path; do
    jobs_page=1
    while :; do
        jobs=$(gh api -X GET "repos/$repo/actions/runs/$run/jobs" -f per_page=100 -f page="$jobs_page" -f filter=all \
            --jq '.jobs[] | select(.runner_name == "buster-zen5-9700x") | [.id, .name] | @tsv')
        while IFS=$'\t' read -r job name; do
            [[ -n "$job" ]] || continue
            gh api "repos/$repo/actions/jobs/$job/logs" 2>/dev/null | grep -a -m 40 -E "job-started\.sh|buster-9700x: (waiting|this job has)|held by:|^[0-9T:.-]+Z +title:|^[0-9T:.-]+Z +link:" > "$out/logs/$job.txt" || true
            start=$(grep -a -m1 'job-started\.sh' "$out/logs/$job.txt" | cut -d' ' -f1)
            has=$(grep -a -m1 'this job has the machine' "$out/logs/$job.txt" | cut -d' ' -f1)
            holder=$(grep -a -m1 'held by:' "$out/logs/$job.txt" | sed -E 's/.*held by: [0-9T:+-]+ ([^:]+):.*/\1/' || true)
            wait=null
            if [[ -n "$start" && -n "$has" ]]; then
                wait=$(( $(date -d "$has" +%s%N) - $(date -d "$start" +%s%N) ))
                wait=$(awk -v n="$wait" 'BEGIN {printf "%.1f", n / 1e9}')
            fi
            printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$run" "$job" "$path" "$name" "${start:-}" "${has:-}" "$wait" "${holder:-}" >> "$out/jobs.tsv"
        done <<< "$jobs"
        (( $(printf '%s\n' "$jobs" | grep -c .) == 100 )) || break
        jobs_page=$((jobs_page + 1))
    done
done < <(jq -r 'select(.conclusion != "skipped") | "\(.id) \(.path)"' "$out/runs.jsonl")
