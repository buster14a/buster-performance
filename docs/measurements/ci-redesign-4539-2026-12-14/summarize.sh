#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# The record's tables from normalize.sh's runs.tsv and runlogs.sh's tables in
# RECORD/logs/:
#
#   summarize.sh RECORD > RECORD/summary.md
#
# Runs are grouped by the redesign phase they tested (classify.sh): 0 is the
# baseline, 2 Phases 1 and 2, then 3, 4 and 5; pull request runs of the
# redesign's own branches ("x") are left out. A group's sample is its passing
# first-attempt runs (conclusion success, run_attempt 1). Pull requests count
# only runs whose rows ran (rows > 0): documentation-only and policy-only
# changes run no rows. Quantiles are nearest-rank: the value at rank
# ceil(q * n) of the sorted sample.
set -euo pipefail
record=${1:?RECORD}
library='
    def rank($q): sort as $s | ($s | length) as $n | if $n == 0 then null else $s[(($q * $n) | ceil) - 1 | if . < 0 then 0 else . end] end;
    def m: if . == null then "-" else (. / 60 * 10 | round / 10 | tostring) end;
    def gb: if . == null then "-" else (. / 1e9 * 100 | round / 100 | tostring) end;
    def pct($a; $b): if $b > 0 then ($a / $b * 1000 | round / 10 | tostring) + "%" else "-" end;
    def num: if . == "-" or . == null or . == "" then null else tonumber end;
    def phasename: {"0": "0 baseline", "2": "2 (Phases 1-2)", "3": "3", "4": "4", "5": "5"}[.] // .;
    def table: split("\n") | map(select(length > 0) | split("\t")) | .[0] as $head | .[1:]
        | map(. as $row | reduce range($head | length) as $i ({}; .[$head[$i]] = $row[$i]));
'
jq -R -s -r "$library"'
    table | map(select(.status == "completed" and .phase != "x") | .group = (.phase | phasename)) as $all
    | [$all[] | select(.conclusion == "success" and .attempt == "1" and (.event != "pull_request" or .workflow != "9700x.yml" or (.rows | num) > 0))] as $green
    | "## Outcomes of every completed run\n",
      "| Phase | Workflow | Event | Completed | Success | Failure | Cancelled | Other |",
      "| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |",
      ($all | group_by([.workflow, .event, .group])[] |
        "| \(.[0].group) | `\(.[0].workflow)` | `\(.[0].event)` | \(length) | \(map(select(.conclusion == "success")) | length) | \(map(select(.conclusion == "failure")) | length) | \(map(select(.conclusion == "cancelled")) | length) | \(map(select(.conclusion != "success" and .conclusion != "failure" and .conclusion != "cancelled")) | length) |"),
      "",
      "## Wall latency of passing first attempts (minutes)\n",
      "| Phase | Workflow | Event | n | min | p50 | p90 | max |",
      "| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |",
      ($green | group_by([.workflow, .event, .group])[] | map(.wall_s | num) as $w |
        "| \(.[0].group) | `\(.[0].workflow)` | `\(.[0].event)` | \(length) | \($w | min | m) | \($w | rank(0.5) | m) | \($w | rank(0.9) | m) | \($w | max | m) |"),
      "",
      "## Hosted runner time and jobs of passing first attempts (`9700x.yml`)\n",
      "Runner-minutes sum each job that ran on a hosted runner; the rounded column rounds each job up to a whole minute first, as GitHub bills.\n",
      "| Phase | Event | n | runner-min p50 | (min-max) | rounded p50 | (min-max) | jobs p50 | candidates p50 | throwaway p50 | (min-max) |",
      "| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |",
      ($green | map(select(.workflow == "9700x.yml")) | group_by([.event, .group])[] |
        map(.runner_s | num) as $r | map(.runner_rounded_min | num) as $rr | map(.throwaway | num) as $t |
        "| \(.[0].group) | `\(.[0].event)` | \(length) | \($r | rank(0.5) | m) | \($r | min | m)-\($r | max | m) | \($rr | rank(0.5)) | \($rr | min)-\($rr | max) | \(map(.jobs | num) | rank(0.5)) | \(map(.candidates | num) | rank(0.5)) | \($t | rank(0.5)) | \($t | min)-\($t | max) |"),
      "",
      "## Runs that failed at an artifact transfer\n",
      "Every completed run of every outcome; a transfer failure is a failed step whose name says it downloads, uploads or publishes an artifact.\n",
      "| Phase | runs | runs with a failed transfer step |",
      "| --- | ---: | ---: |",
      ($all | group_by(.group)[] | "| \(.[0].group) | \(length) | \(map(select((.transfer_failures | num // 0) > 0)) | length) |"),
      "",
      "## AVX-512 draw qualification of passing first attempts (`9700x.yml`)\n",
      "Qualification counts the draws'"'"' probe artifacts (`-probe-L-C-yes*` against `-no`) over the whole sample.\n",
      "| Phase | Event | n | probes | qualified | rate |",
      "| --- | --- | ---: | ---: | ---: | ---: |",
      ($green | map(select(.workflow == "9700x.yml")) | group_by([.event, .group])[] |
        (map(.probes_yes | num) | add) as $y | (map(.probes_no | num) | add) as $no |
        "| \(.[0].group) | `\(.[0].event)` | \(length) | \($y + $no) | \($y) | \(pct($y; $y + $no)) |")
' "$record/runs.tsv"
xz -dc "$record/jobs.tsv.xz" > "${TMPDIR:-/tmp}/summarize-jobs.$$"
jq -n -r --rawfile runs "$record/runs.tsv" --rawfile jobs "${TMPDIR:-/tmp}/summarize-jobs.$$" "$library"'
    ($runs | table | map(select(.workflow == "9700x.yml" and .event == "merge_group" and .status == "completed" and .conclusion == "success" and .attempt == "1" and .phase != "x"))
        | map({key: .run, value: (.phase | phasename)}) | from_entries) as $green
    | ($jobs | table | map(select($green[.run] != null and .attempt == "1" and .started_at != "-" and .completed_at != "-" and .conclusion != "skipped")
        | . + {workflow: (.name | capture("^Auxiliary \\((?<w>[a-z-]+\\.yml)\\)").w // null)}) | map(select(.workflow != null))) as $aux
    | "",
      "## Auxiliary workflows inside passing first-attempt queue runs\n",
      "Span: the first auxiliary job'"'"'s start to the last one'"'"'s end, for the runs whose change selected the workflow.\n",
      "| Phase | Workflow | runs | span p50 (min) | (min-max) | runner-min p50 |",
      "| --- | --- | ---: | ---: | ---: | ---: |",
      ($aux | group_by([.workflow, $green[.run]])[] | .[0].workflow as $w | $green[.[0].run] as $g
        | (group_by(.run) | map({span: ((map(.completed_at | fromdate) | max) - (map(.started_at | fromdate) | min)), runner: (map(.seconds | num) | add)})) as $per
        | "| \($g) | `\($w)` | \($per | length) | \($per | map(.span) | rank(0.5) | m) | \($per | map(.span) | min | m)-\($per | map(.span) | max | m) | \($per | map(.runner) | rank(0.5) | m) |")
'
rm -f "${TMPDIR:-/tmp}/summarize-jobs.$$"
logs="$record/logs"
[[ -d "$logs" ]] || exit 0
# runlogs.sh's tables are headerless; give each its columns.
header()
{
    local file=$1 columns=$2
    printf '%s\n' "$columns"
    if [[ "$file" == *.xz ]]; then xz -dc "$file"; else cat "$file"; fi
}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
header "$logs/uploads.tsv.xz" $'cohort\trun\tjob\tartifact\tbytes' > "$work/uploads"
header "$logs/warnings.tsv" $'cohort\trun\tjob\tkind\ttext' > "$work/warnings"
header "$logs/builders.tsv" $'cohort\trun\tjob\trow\titem\tdistance\tancestor\tcacheable\thits\tremote\tbuild_s' > "$work/builders"
header "$logs/fuzz.tsv" $'cohort\trun\tjob\titem\truns\tseed\telf' > "$work/fuzz"
header "$logs/headings.tsv.xz" $'cohort\trun\tjob\trow\titem\tstatus\ttitle' > "$work/headings"
jq -n -r --rawfile runs "$record/runs.tsv" --rawfile uploads "$work/uploads" --rawfile warnings "$work/warnings" --rawfile builders "$work/builders" --rawfile fuzz "$work/fuzz" --rawfile headings "$work/headings" "$library"'
    ($runs | table | map({key: .run, value: .phase}) | from_entries) as $phase
    | ($uploads | table | map(.group = ($phase[.run] // "-" | phasename))) as $up
    | ($up | map(.run) | unique) as $sampled
    | ($warnings | table | map(.group = ($phase[.run] // "-" | phasename))) as $warn
    | ($builders | table | map(.group = ($phase[.run] // "-" | phasename))) as $build
    | ($fuzz | table | map(.group = ($phase[.run] // "-" | phasename))) as $fz
    | ($headings | table | map(.group = ($phase[.run] // "-" | phasename))) as $head
    | ($up | group_by(.run) | map({run: .[0].run, group: .[0].group, count: length, bytes: (map(.bytes | num) | add)})) as $per
    | "",
      "## Artifact volume of passing first-attempt queue runs, from their logs\n",
      "Every upload line (\"Artifact NAME has been successfully uploaded! Final size is N bytes\") of the run'"'"'s job logs, so artifacts whose 1-day retention has expired still count.\n",
      "| Phase | runs | artifacts p50 | (min-max) | GB p50 | (min-max) |",
      "| --- | ---: | ---: | ---: | ---: | ---: |",
      ($per | group_by(.group)[] | map(.count) as $c | map(.bytes) as $b |
        "| \(.[0].group) | \(length) | \($c | rank(0.5)) | \($c | min)-\($c | max) | \($b | rank(0.5) | gb) | \($b | min | gb)-\($b | max | gb) |"),
      "",
      "Largest artifact families, mean MB per run:\n",
      "| Family | " + ([$per[].group] | unique | join(" | ")) + " |",
      "| --- | " + ([$per[].group] | unique | map("---:") | join(" | ")) + " |",
      ([$per[].group] | unique) as $groups
      | ($per | group_by(.group) | map({key: .[0].group, value: length}) | from_entries) as $n
      | ($up | map(.family = (.artifact | gsub("[0-9a-f]{64}"; "H") | gsub("[0-9]+"; "N")))) as $fam
      | ($fam | group_by(.family) | map({family: .[0].family, total: (map(.bytes | num) | add), by: (group_by(.group) | map({key: .[0].group, value: (map(.bytes | num) | add)}) | from_entries)}) | sort_by(-.total) | .[:12][]
        | . as $f | "| `\($f.family)` | " + ($groups | map(($f.by[.] // 0) / ($n[.] // 1) / 1e6 | round | tostring) | join(" | ")) + " |"),
      "",
      "## Transfer retries in the sampled queue runs\n",
      "download-retry: `.github/actions/download-artifact-retry` (#4541) printed \"Artifact download attempt N/3 failed\" and retried. parent-retry: `tools/ci/parent-objects.sh` retried an ancestor archive download.\n",
      "| Phase | runs read | download-retry | parent-retry |",
      "| --- | ---: | ---: | ---: |",
      ($per | group_by(.group)[] | .[0].group as $g |
        "| \($g) | \(length) | \([$warn[] | select(.group == $g and .kind == "download-retry")] | length) | \([$warn[] | select(.group == $g and .kind == "parent-retry")] | length) |"),
      "",
      "## Parent-object reuse by vector builders of the sampled queue runs\n",
      "A builder is the item that compiles its configuration'"'"'s compiler. Hits are ccache'"'"'s remote-storage hits (the restored ancestor archive) over cacheable calls; build s sums the job'"'"'s successful \"Build ...\" steps.\n",
      "| Phase | Item | builders | used an ancestor | hits / cacheable | hit rate | build s p50 | (min-max) |",
      "| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |",
      ($build | map(select(.row == "vector" or .row == "native")) | group_by([.row, .item, .group])[] |
        (map(.cacheable | num // 0) | add) as $c | (map(.remote | num // 0) | add) as $h | map(.build_s | num) as $s |
        "| \(.[0].group) | \(.[0].row) \(.[0].item) | \(length) | \(map(select(.distance != "-" and .distance != "none")) | length) | \($h) / \($c) | \(pct($h; $c)) | \($s | rank(0.5)) | \($s | min)-\($s | max) |"),
      "",
      "## Fuzz campaigns of the sampled queue runs\n",
      "Each libFuzzer \"Done N runs\" line with the seed it reported; the ELF column counts the campaigns whose log showed the ELF import'"'"'s entry.\n",
      "| Phase | runs read | campaigns | runs each | seeds | ELF entry | jobs |",
      "| --- | ---: | ---: | --- | --- | ---: | ---: |",
      ($fz | group_by(.group)[] | .[0].group as $g |
        "| \($g) | \([$per[] | select(.group == $g)] | length) | \(length) | \(map(.runs) | unique | join(", ")) | \(map(.seed) | unique | join(", ")) | \(map(select(.elf == "1")) | length) | \(map(.job) | unique | length) |"),
      "",
      "## Inventory headings executed by each configuration of the sampled queue runs\n",
      "Distinct headings the parallel runner reported (passed, skipped by policy or failed) across a configuration'"'"'s shards, per run: min-max over the sample.\n",
      "| Phase | runs | native none | vector none | address | thread | memory |",
      "| --- | ---: | ---: | ---: | ---: | ---: | ---: |",
      ($head | map(select(.row == "vector" or .row == "native")) | map(.config = (if .row == "native" then "native" else ({"n": "none", "a": "address", "t": "thread", "m": "memory"}[.item[0:1]] // "?") end)) | group_by(.group)[] | .[0].group as $g
        | (group_by(.run) | map(. as $r | {run: $r[0].run, counts: ($r | group_by(.config) | map({key: .[0].config, value: (map(.title) | unique | length)}) | from_entries)})) as $byrun
        | def span($k): ($byrun | map(.counts[$k] // 0)) as $v | "\($v | min)-\($v | max)";
          "| \($g) | \($byrun | length) | \(span("native")) | \(span("none")) | \(span("address")) | \(span("thread")) | \(span("memory")) |")
'
xz -dc "$record/jobs.tsv.xz" > "$work/jobs"
jq -n -r --rawfile runs "$record/runs.tsv" --rawfile jobs "$work/jobs" --rawfile headings "$work/headings" "$library"'
    def family: if test("^Auxiliary \\((?<w>[a-z-]+\\.yml)\\)") then capture("^Auxiliary \\((?<w>[a-z-]+\\.yml)\\)").w
        elif test("^libFuzzer") then "fuzz row" elif test("\\(native") then "native row" elif test("\\(vector") then "vector row" else . end;
    ($runs | table | map(select(.workflow == "9700x.yml" and .event == "merge_group" and .status == "completed" and .conclusion == "success" and .attempt == "1" and .phase != "x"))
        | map({key: .run, value: {group: (.phase | phasename), created: (.created_at | fromdate)}}) | from_entries) as $green
    | ($headings | table | map(select(.row == "vector") | {key: .job, value: .item}) | from_entries) as $item
    | ($jobs | table | map(select($green[.run] != null and .attempt == "1" and .completed_at != "-" and .conclusion != "skipped"))) as $j
    | ($j | map(select(.name | test("^(Integration qualification|Coverage record|Cancel invalidated|Stop a failing)") | not)) | group_by(.run)
        | map(max_by(.completed_at | fromdate) | {group: $green[.run].group, last: (.name | family)})) as $last
    | ($j | map(select($item[.job] != null) | {run, group: $green[.run].group,
            config: ({"n": "none", "a": "address", "t": "thread", "m": "memory"}[$item[.job][0:1]]),
            end: ((.completed_at | fromdate) - $green[.run].created)})
        | group_by(.run) | map({group: .[0].group, ends: (group_by(.config) | map({key: .[0].config, value: (map(.end) | max)}) | from_entries)})
        | map(. + {last: (.ends | to_entries | max_by(.value) | .key)})) as $configs
    | "",
      "## Critical path of passing first-attempt queue runs\n",
      "The last job to end in each run, leaving out the qualification and record jobs that wait for all the others:\n",
      "| Phase | runs | vector row | build.yml | fuzz row | native row | other |",
      "| --- | ---: | ---: | ---: | ---: | ---: | ---: |",
      ($last | group_by(.group)[] | .[0].group as $g | (map(.last) | group_by(.) | map({key: .[0], value: length}) | from_entries) as $c |
        "| \($g) | \(length) | \($c["vector row"] // 0) | \($c["build.yml"] // 0) | \($c["fuzz row"] // 0) | \($c["native row"] // 0) | \(length - ($c["vector row"] // 0) - ($c["build.yml"] // 0) - ($c["fuzz row"] // 0) - ($c["native row"] // 0)) |"),
      "",
      "When each vector configuration'"'"'s last item ended, minutes after the run'"'"'s creation (p50 over the runs whose logs were read), and how often each configuration ended last:\n",
      "| Phase | runs | none | address | thread | memory | last: address | thread | memory | none |",
      "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |",
      ($configs | group_by(.group)[] | .[0].group as $g |
        "| \($g) | \(length) | \(map(.ends.none) | rank(0.5) | m) | \(map(.ends.address) | rank(0.5) | m) | \(map(.ends.thread) | rank(0.5) | m) | \(map(.ends.memory) | rank(0.5) | m) | \(map(select(.last == "address")) | length) | \(map(select(.last == "thread")) | length) | \(map(select(.last == "memory")) | length) | \(map(select(.last == "none")) | length) |")
'
