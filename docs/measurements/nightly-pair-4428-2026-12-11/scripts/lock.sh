#!/bin/bash
# lock.sh RUN LOGS: for each successful job of RUN whose log (LOGS/JOB.log, from gh api .../jobs/JOB/logs) has the runner
# hook's "buster-9700x: this job has the machine" line, the wait (job start to that line) and the hold (that line to
# the job's completion), in seconds.
set -euo pipefail
run=${1:?}
logs=${2:?}
gh api "repos/buster14a/buster/actions/runs/$run/jobs?per_page=100" \
    --jq '.jobs[] | select(.conclusion == "success") | [.id, .name, .started_at, .completed_at] | @tsv' |
while IFS=$'\t' read -r id name started completed; do
    f="$logs/$id.log"
    [ -f "$f" ] || continue
    held=$(grep -m1 "buster-9700x: this job has the machine" "$f" | cut -c1-19) || true
    [ -n "$held" ] || continue
    s=$(date -u -d "$started" +%s)
    c=$(date -u -d "$completed" +%s)
    h=$(date -u -d "${held}Z" +%s)
    printf '%s\twait %4d s\thold %4d s\t%s\n' "${started:11:8}" $((h - s)) $((c - h)) "$name"
done | sort
