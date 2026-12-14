#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# What the auxiliary workflows' jobs checked, from their job logs:
#
#   auxiliary.sh RAW COHORT WORKFLOW EVENT LIMIT >> auxiliary.tsv
#
# For the cohort's latest LIMIT passing first-attempt runs of WORKFLOW/EVENT
# (9700x.yml merge_group runs count only when an Auxiliary (build.yml) or
# Auxiliary (selfhost.yml) job ran), each job that took a regressions or
# bootstrap item, or ran the self-host harness, gives one line:
#   cohort run job item regression_ok smoke_ok smoke probe_execute bootstrap_units bootstrap_link
# regression_ok counts "build-regression: ok:" lines; smoke_ok the
# "selfhost: smoke NAME: ... status 0" lines of smoke's records; probe_execute,
# bootstrap_units and bootstrap_link count selfhost.c's records of those kinds.
set -euo pipefail
raw=${1:?RAW} cohort=${2:?COHORT} workflow=${3:?WORKFLOW} event=${4:?EVENT} limit=${5:?LIMIT}
repository=buster14a/buster
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
list="$raw/$cohort/runs-$workflow-$event.json"
jq -r '[.[] | select(.status == "completed" and .conclusion == "success" and .run_attempt == 1)] | sort_by(.created_at) | reverse | .[] | .id' "$list" > "$work/runs"
taken=0
while IFS= read -r run && (( taken < limit )); do
    jobs="$raw/$cohort/jobs/$run.json"
    [[ -s "$jobs" ]] || continue
    jq -r '.jobs[] | select(.conclusion == "success")
        | select((.name | test("\\((regressions|bootstrap)\\)$")) and any(.steps[]?; .name == "Check out triggering commit" and .conclusion == "success")
            or (.name | test("Self-host harness regression tests|Build regressions$|Check the build.s regressions")))
        | .id' "$jobs" > "$work/jobs"
    [[ -s "$work/jobs" ]] || continue
    taken=$((taken + 1))
    while IFS= read -r job; do
        : > "$work/job.log"
        for attempt in 1 2 3; do
            if timeout 120 gh api "repos/$repository/actions/jobs/$job/logs" > "$work/job.log" 2> /dev/null; then break; fi
            : > "$work/job.log"
            sleep $((attempt * 3))
        done
        awk -v cohort="$cohort" -v run="$run" -v job="$job" '
            { line = $0; sub(/^[0-9T:.Z-]+ /, "", line) }
            item == "" && line ~ /^Vector item [a-z][0-9]+:/ { item = line; sub(/^Vector item /, "", item); sub(/:.*/, "", item) }
            line ~ /^build-regression: ok:/ { regression++ }
            line ~ /^selfhost: smoke [a-z0-9-]+: / { smoke++; if (line ~ /status 0$/) smoke_ok++ }
            line ~ /^selfhost: probe-execute / { probe++ }
            line ~ /^selfhost: bootstrap-unit / { units++ }
            line ~ /^selfhost: bootstrap-link/ { link++ }
            END { printf "%s\t%s\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\n", cohort, run, job, item == "" ? "-" : item, regression, smoke_ok, smoke, probe, units, link }
        ' "$work/job.log"
    done < "$work/jobs"
done < "$work/runs"
