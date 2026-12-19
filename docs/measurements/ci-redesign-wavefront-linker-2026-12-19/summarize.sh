#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# Produce summary.md from normalize.sh's runs/jobs, runlogs.sh's log tables,
# execution.sh's execution audit and coverage.sh's headings audit.
#   summarize.sh RECORD > RECORD/summary.md
set -euo pipefail
record=${1:?RECORD}
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
unpack() { if [[ -f "$1.xz" ]]; then xz -dc "$1.xz"; else cat "$1"; fi; }
unpack "$record/jobs.tsv" > "$w/jobs.tsv"
for name in uploads warnings builders headings fuzz; do
    if [[ -f "$record/logs/$name.tsv.xz" || -f "$record/logs/$name.tsv" ]]; then unpack "$record/logs/$name.tsv" > "$w/$name.tsv"; fi
done
library='
    def rank($q): sort as $s | ($s | length) as $n | if $n == 0 then null else $s[(($q * $n) | ceil) - 1 | if . < 0 then 0 else . end] end;
    def rnd: if . == null then "-" else ((. * 10 | round) / 10 | tostring) end;
    def r0: if . == null then "-" else (round | tostring) end;
    def gb: if . == null then "-" else ((. / 1e9 * 100 | round) / 100 | tostring) end;
    def pct($a; $b): if $b > 0 then ((($a / $b) * 1000 | round) / 10 | tostring) + "%" else "-" end;
    def num: if . == "-" or . == null or . == "" then null else tonumber end;
    def phasename: {"0":"baseline","1":"Phase 1","2":"Phase 2","3":"Phase 3","4":"Phase 4","5":"Phase 5","6":"Phase 6"}[.] // .;
    def table: split("\n") | map(select(length > 0) | split("\t")) | .[0] as $head | .[1:]
        | map(. as $row | reduce range($head | length) as $i ({}; .[$head[$i]] = $row[$i]));
    def green: select(.status == "completed" and .conclusion == "success" and .attempt == "1" and .phase != "x" and (.event != "pull_request" or (.rows | num) > 0));
    def completed: select(.status == "completed" and .phase != "x");
'
jq -n -r --rawfile runstext "$record/runs.tsv" "$library"'
    ($runstext | table) as $rows
    | [$rows[] | completed | .group = (.phase | phasename)] as $all
    | [$rows[] | green | select(.event == "pull_request" or .event == "merge_group")] as $green
    | "## Outcomes of every completed 9700x.yml run\n",
      "| Phase | Event | Completed | Success | Failure | Cancelled | Other |",
      "| --- | --- | ---: | ---: | ---: | ---: | ---: |",
      ($all | group_by([.group, .event])[] |
        "| \(.[0].group) | `\(.[0].event)` | \(length) | \(map(select(.conclusion == "success")) | length) | \(map(select(.conclusion == "failure")) | length) | \(map(select(.conclusion == "cancelled")) | length) | \(map(select(.conclusion != "success" and .conclusion != "failure" and .conclusion != "cancelled")) | length) |"),
      "",
      "## Wall time, runner-minutes, active jobs and throwaway redraws of passing first attempts\n",
      "Passing first-attempt runs whose rows ran for pull requests. Runner-minutes sum completed_at - started_at over GitHub-hosted jobs that ran. Throwaway redraws are draw candidate jobs whose Check out triggering commit step did not succeed (all under 35 s).",
      "| Phase | Event | n | wall p50 (s) | p90 | max | runner-min p50 | p90 | max | jobs p50 | p90 | throwaway p50 | p90 |",
      "| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |",
      ($green | group_by([(.phase | phasename), .event])[] |
        map(.wall_s | num) as $wall | map(.runner_s | num / 60) as $rm | map(.jobs | num) as $jobs | map(.throwaway | num) as $th |
        "| \(.[0].phase | phasename) | `\(.[0].event)` | \(length) | \($wall | rank(0.5) | rnd) | \($wall | rank(0.9) | rnd) | \($wall | max | rnd) | \($rm | rank(0.5) | rnd) | \($rm | rank(0.9) | rnd) | \($rm | max | rnd) | \($jobs | rank(0.5) | r0) | \($jobs | rank(0.9) | r0) | \($th | rank(0.5) | r0) | \($th | rank(0.9) | r0) |"),
      "",
      "## AVX-512 draw qualification of passing first attempts\n",
      "All drawn rows (vector; baseline also native and fuzz): probe artifacts `-probe-L-C-yes*` over all probe artifacts.",
      "| Phase | Event | n | probes | qualified | rate |",
      "| --- | --- | ---: | ---: | ---: | ---: |",
      ($green | group_by([(.phase | phasename), .event])[] |
        (map(.probes_yes | num) | add) as $y | (map(.probes_no | num) | add) as $no |
        "| \(.[0].phase | phasename) | `\(.[0].event)` | \(length) | \($y + $no) | \($y) | \(pct($y; $y + $no)) |")
' > "$w/summary.md"

if [[ -s "$w/uploads.tsv" ]]; then
jq -n -r --rawfile runstext "$record/runs.tsv" --rawfile uploads "$w/uploads.tsv" "$library"'
    ($runstext | table) as $rows
    | ($uploads | split("\n") | map(select(length > 0) | split("\t"))) as $up
    | ($rows | map(green | {key: .run, value: {phase: (.phase | phasename), event: .event}}) | from_entries) as $byrun
    | [$up[] | select($byrun[.[1]] != null) | {run: .[1], bytes: (.[4] | tonumber)} + $byrun[.[1]]] as $u
    | ($u | group_by(.run) | map({phase: .[0].phase, event: .[0].event, count: length, bytes: (map(.bytes) | add)})) as $per
    | "",
      "## Artifact volume from sampled run logs\n",
      "Every upload line in the sampled runs logs, including 1-day artifacts expired from the API listing, joined to the run phase and event.",
      "| Phase | Event | sampled runs | artifacts p50 | min-max | GB p50 | min-max |",
      "| --- | --- | ---: | ---: | ---: | ---: | ---: |",
      ($per | group_by([.phase, .event])[] | map(.count) as $c | map(.bytes) as $b |
        "| \(.[0].phase) | `\(.[0].event)` | \(length) | \($c | rank(0.5) | r0) | \($c | min | r0)-\($c | max | r0) | \($b | rank(0.5) | gb) | \($b | min | gb)-\($b | max | gb) |")
' >> "$w/summary.md"
fi

if [[ -s "$w/jobs.tsv" ]]; then
jq -n -r --rawfile runstext "$record/runs.tsv" --rawfile jobs "$w/jobs.tsv" "$library"'
    ($runstext | table) as $rows
    | ($jobs | table) as $jobs
    | ($rows | map(green | {key: .run, value: {phase: (.phase | phasename), event: .event}}) | from_entries) as $green
    | ($jobs | map(select($green[.run] != null and .attempt == "1" and .completed_at != "-" and .conclusion != "skipped"
        and (.name | test("^(Integration qualification|Coverage record|Cancel invalidated|Stop a failing)") | not)))
      | map(. + {family: (if (.name | startswith("Tests on Ubuntu")) then "vector"
          elif (.name | startswith("Wavefront gates")) then "wavefront"
          elif (.name | startswith("libFuzzer")) then "fuzz"
          elif (.name | startswith("Auxiliary (build.yml)")) then "build.yml"
          elif (.name | startswith("Clang Static Analyzer")) then "analyzer"
          elif (.name | startswith("CI glue")) then "glue"
          elif (.name | startswith("First-party")) then "performance"
          elif (.name | startswith("Native")) then "native"
          else "other" end)})) as $alljobs
    | ($alljobs | group_by(.run) | map(max_by(.completed_at | fromdate))) as $last
    | ($rows | map({key: .run, value: (.created_at | fromdate)}) | from_entries) as $created
    | ($last | map(. + $green[.run] + {end_s: (((.completed_at | fromdate) - $created[.run]) | if . < 0 then 0 else . end)})) as $lastend
    | "",
      "## Critical path of passing first attempts (last job to end)\n",
      "The last job to end in each run, leaving out qualification, coverage record, stale and stop jobs. Families count runs whose last job belongs to that row. End is seconds after the run creation.",
      "| Phase | Event | n | vector | wavefront | fuzz | analyzer | glue | performance | build.yml | other | last end p50 (s) | last job dur p50 (s) |",
      "| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |",
      ($lastend | group_by([.phase, .event])[] |
        .[0].phase as $p | .[0].event as $e |
        def countfam($f): map(select(.family == $f)) | length;
        "| \($p) | `\($e)` | \(length) | \(countfam("vector")) | \(countfam("wavefront")) | \(countfam("fuzz")) | \(countfam("analyzer")) | \(countfam("glue")) | \(countfam("performance")) | \(countfam("build.yml")) | \(length - countfam("vector") - countfam("wavefront") - countfam("fuzz") - countfam("analyzer") - countfam("glue") - countfam("performance") - countfam("build.yml")) | \(map(.end_s) | rank(0.5) | rnd) | \(map(.seconds | num) | rank(0.5) | rnd) |")
' >> "$w/summary.md"
fi

if [[ -s "$record/coverage/execution.tsv" ]]; then
jq -n -r --rawfile exectext "$record/coverage/execution.tsv" "$library"'
    ($exectext | table) as $e
    | "",
      "## Executed checks in passing first attempts (count of runs with a successful execution)\n",
      "From the jobs listing of every passing first-attempt pull request and merge-queue run. Performance old is the baseline in-row step; Performance new is the standalone job. fl1 all counts both linker campaigns and their crash proof; fw1 all counts the Wavefront fuzzer and its proof.",
      "| Phase | Event | n | policy | constrained | glue | performance old | performance new | analyzer old | analyzer new | wf compile | w1 | m1 MSan | t1 TSan | wf verdict | sanitizer setup | sanitizer audit | fl1 all | fw1 all | fuzz verdict |",
      "| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |",
      ($e | group_by([(.phase | phasename), .event])[] |
        length as $n |
        def pos($k): map(select((.[$k] | num) > 0)) | length;
        def oldperf: map(select((.perf_old | num) > 0 and (.perf_success | num) == 0)) | length;
        def both($a; $b): map(select((.[$a] | num) > 0 and (.[$b] | num) > 0)) | length;
        def three($a; $b; $c): map(select((.[$a] | num) > 0 and (.[$b] | num) > 0 and (.[$c] | num) > 0)) | length;
        "| \(.[0].phase | phasename) | `\(.[0].event)` | \($n) | \(pos("policy_ok")) | \(pos("constrained")) | \(pos("glue_success")) | \(oldperf) | \(pos("perf_success")) | \(pos("analyze_old")) | \(pos("analyze_new")) | \(pos("analyze_wf_compile")) | \(pos("wf_w1")) | \(pos("wf_msan")) | \(pos("wf_tsan")) | \(pos("wf_verdict")) | \(pos("san_setup")) | \(pos("san_audit")) | \(three("fuzz_linker"; "fuzz_linker_override"; "fuzz_linker_proof")) | \(both("fuzz_wavefront"; "fuzz_wavefront_proof")) | \(pos("fuzz_verdict")) |")
' >> "$w/summary.md"
fi

if [[ -s "$record/coverage/headings.tsv" ]]; then
    {
        printf '\n## Inventory heading coverage (sampled runs)\n\n'
        printf 'Each inventory heading of the run commit, compared with the distinct headings the parallel runner reported for each configuration. `repeated` is the expected builder-step and skipped-inventory pair for Check unity fixture ownership without rebuilding.\n\n'
        printf '| Cohort | Config | config-runs | inventory | missing | extra | repeated |\n| --- | --- | ---: | ---: | ---: | ---: | ---: |\n'
        awk -F'\t' 'NR > 1 && $4 != "all" { k = $2 "\t" $4; n[k] += 1; inv[k] += $5; miss[k] += $8; extra[k] += $9; rep[k] += $10 }
            END { for (k in n) printf "| %s | %s | %d | %d | %d | %d | %d |\n", substr(k, 1, index(k, "\t") - 1), substr(k, index(k, "\t") + 1), n[k], inv[k] / n[k], miss[k], extra[k], rep[k] }' "$record/coverage/headings.tsv" | sort
    } >> "$w/summary.md"
fi

cat "$w/summary.md"
