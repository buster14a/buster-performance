#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# Turn collect.sh's raw 9700x responses into the record tables:
#   normalize.sh RAW OUTPUT [PHASES]
#
# OUTPUT/runs.tsv, OUTPUT/jobs.tsv.xz, OUTPUT/artifacts.tsv.xz.
# Definitions: wall_s = updated_at - created_at; runner_s = sum of
# completed_at - started_at over GitHub-hosted jobs that ran; runner_rounded_min
# rounds each such job up to a minute; jobs = jobs that ran; candidates = draw
# candidate jobs; throwaway = candidates whose "Check out triggering commit"
# step did not succeed; probes_yes/no = probe artifacts; artifacts/artifact_bytes
# = the current artifact listing; rows = test/fuzz row jobs; transfer_failures =
# failed steps whose names name an artifact transfer.
set -euo pipefail
raw=${1:?RAW} output=${2:?OUTPUT} phases=${3:-}
mkdir -p "$output"
declare -A phase_of
if [[ -n "$phases" ]]; then
    while IFS=$'\t' read -r run phase method; do phase_of[$run]=$phase; done < <(tail -n +2 "$phases")
fi
printf 'cohort\tphase\tworkflow\tevent\trun\tattempt\tstatus\tconclusion\tcreated_at\tupdated_at\twall_s\trunner_s\trunner_rounded_min\tjobs\trows\tcandidates\tthrowaway\tprobes_yes\tprobes_no\tartifacts\tartifact_bytes\ttransfer_failures\thead_branch\tsha\n' > "$output/runs.tsv"
printf 'cohort\trun\tattempt\tjob\tconclusion\tstarted_at\tcompleted_at\tseconds\thosted\tname\n' > "$output/jobs.tsv"
printf 'cohort\trun\tartifact\tbytes\texpired\tname\n' > "$output/artifacts.tsv"
for directory in "$raw"/*/; do
    cohort=$(basename "$directory")
    for list in "$directory"runs-9700x.yml.json; do
        [[ -e "$list" ]] || continue
        jq -c '.[]' "$list" | while IFS= read -r run; do
            id=$(jq -r '.id' <<< "$run")
            jobs="$directory/jobs/$id.json"; artifacts="$directory/artifacts/$id.json"
            [[ -s "$jobs" ]] || jobs=/dev/null
            [[ -s "$artifacts" ]] || artifacts=/dev/null
            jq -nr --arg cohort "$cohort" --arg phase "${phase_of[$id]:--}" --argjson run "$run" \
                --slurpfile jobs <(cat "$jobs") --slurpfile artifacts <(cat "$artifacts") '
                def ran: (.runner_id // 0) > 0 and .started_at != null and .completed_at != null and .conclusion != "skipped";
                def seconds: ((.completed_at | fromdate) - (.started_at | fromdate)) | if . < 0 then 0 else . end;
                def hosted: ((.labels // []) | index("self-hosted")) == null;
                ($jobs[0].jobs // []) as $all
                | [$all[] | select(.run_attempt == 1)] as $attempt1
                | [$attempt1[] | select(ran)] as $ran
                | ($artifacts[0].artifacts // []) as $art
                | [$ran[] | select(.name | test("Vector draw [0-9]+, candidate [0-9]+"))] as $candidates
                | [$candidates[] | select(([.steps[]? | select(.name == "Check out triggering commit") | .conclusion] | first // "skipped") != "success")] as $throwaway
                | [
                    $cohort, $phase, "9700x.yml", $run.event, $run.id, $run.run_attempt, $run.status, ($run.conclusion // "-"),
                    $run.created_at, $run.updated_at,
                    (if $run.status == "completed" then (($run.updated_at | fromdate) - ($run.created_at | fromdate)) else "-" end),
                    (if $jobs[0] == null then "-" else ([$ran[] | select(hosted) | seconds] | add // 0) end),
                    (if $jobs[0] == null then "-" else ([$ran[] | select(hosted) | seconds / 60 | ceil] | add // 0) end),
                    (if $jobs[0] == null then "-" else ($ran | length) end),
                    (if $jobs[0] == null then "-" else ([$ran[] | select(.name | test("^(Tests on Ubuntu|libFuzzer)"))] | length) end),
                    (if $jobs[0] == null then "-" else ($candidates | length) end),
                    (if $jobs[0] == null then "-" else ($throwaway | length) end),
                    (if $artifacts[0] == null then "-" else ([$art[] | select(.name | test("-probe-[0-9]+-[0-9]+-yes"))] | length) end),
                    (if $artifacts[0] == null then "-" else ([$art[] | select(.name | test("-probe-[0-9]+-[0-9]+-no$"))] | length) end),
                    (if $artifacts[0] == null then "-" else ($art | length) end),
                    (if $artifacts[0] == null then "-" else ([$art[].size_in_bytes] | add // 0) end),
                    (if $jobs[0] == null then "-" else ([$all[] | .steps[]? | select(.conclusion == "failure" and (.name | test("[Dd]ownload|[Uu]pload|Publish|artifact")))] | length) end),
                    $run.head_branch,
                    ($run.head_sha // "-")
                  ] | @tsv' >> "$output/runs.tsv"
            if [[ "$jobs" != /dev/null ]]; then
                jq -r --arg cohort "$cohort" --arg run "$id" '
                    .jobs[] | [$cohort, $run, .run_attempt, .id, (.conclusion // "-"), (.started_at // "-"), (.completed_at // "-"),
                    (if .started_at != null and .completed_at != null then ((.completed_at | fromdate) - (.started_at | fromdate)) else "-" end),
                    (if ((.labels // []) | index("self-hosted")) == null then 1 else 0 end), .name] | @tsv' "$jobs" >> "$output/jobs.tsv"
            fi
            if [[ "$artifacts" != /dev/null ]]; then
                jq -r --arg cohort "$cohort" --arg run "$id" '.artifacts[] | [$cohort, $run, .id, .size_in_bytes, .expired, .name] | @tsv' "$artifacts" >> "$output/artifacts.tsv"
            fi
        done
    done
done
xz -9 -f "$output/jobs.tsv" "$output/artifacts.tsv"
printf 'normalize: %s runs\n' "$(($(wc -l < "$output/runs.tsv") - 1))"
