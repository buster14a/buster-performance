#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# Per-run executed-job/step audit from the raw GitHub jobs listing for each
# passing first-attempt 9700x.yml pull-request or merge-queue run.
#   execution.sh RAW RUNS > coverage/execution.tsv
set -euo pipefail
raw=${1:?RAW} runs=${2:?RUNS}
printf 'run\tcohort\tphase\tevent\tanalyze_old\tanalyze_new\tanalyze_wf_compile\ttests_suite\tsan_setup\tsan_audit\tconstrained\tperf_success\tperf_skipped\tperf_old\tglue_success\tpolicy_ok\twf_w1\twf_msan\twf_tsan\twf_verdict\tfuzz_linker\tfuzz_linker_override\tfuzz_linker_proof\tfuzz_wavefront\tfuzz_wavefront_proof\tfuzz_verdict\n'
awk -F'\t' 'NR == 1 { for (i = 1; i <= NF; i++) col[$i] = i; next }
    $col["status"] == "completed" && $col["conclusion"] == "success" && $col["attempt"] == "1" &&
    ($col["event"] == "pull_request" || $col["event"] == "merge_group") &&
    $col["phase"] != "x" && ($col["event"] != "pull_request" || ($col["rows"] + 0) > 0) {
        print $col["run"] "\t" $col["cohort"] "\t" $col["phase"] "\t" $col["event"]
    }' "$runs" > /tmp/execution-runs.$$
while IFS=$'\t' read -r run cohort phase event; do
    jobfile=$(find "$raw" -path "*/jobs/$run.json" -print -quit)
    if [[ -z "$jobfile" ]]; then
        printf '%s\t%s\t%s\t%s\tunresolved\n' "$run" "$cohort" "$phase" "$event"
        continue
    fi
    jq -r --arg run "$run" --arg cohort "$cohort" --arg phase "$phase" --arg event "$event" '
        def okstep($name): [.jobs[]? | select(.run_attempt == 1) | .steps[]? | select(.name == $name and .conclusion == "success")] | length;
        def okjob($prefix): [.jobs[]? | select(.run_attempt == 1 and (.name == $prefix) and .conclusion == "success")] | length;
        def skipjob($prefix): [.jobs[]? | select(.run_attempt == 1 and (.name == $prefix) and .conclusion == "skipped")] | length;
        . as $doc
        | [
            $run, $cohort, $phase, $event,
            okstep("Analyze each Release compiler translation unit"),
            okstep("Analyze each Release compiler translation unit, buster-ld and the wavefront drivers"),
            okstep("Compile the wavefront drivers"),
            okstep("Run correctness tests within the hosted CPU budget"),
            okstep("Set fatal sanitizer policy and verify every enabled detector"),
            okstep("Reject sanitizer reports even from expected-failure subprocesses"),
            okstep("Check constrained arenas"),
            okjob("First-party performance readers"),
            skipjob("First-party performance readers"),
            okstep("Test first-party performance readers and frozen imports on Ubuntu 26.04"),
            okjob("CI glue fixtures"),
            ([.jobs[]? | select(.run_attempt == 1 and .name == "Measurement storage policy" and .conclusion == "success")] | length),
            okstep("Run the wavefront gates"),
            okstep("Run the wavefront gates under MemorySanitizer"),
            okstep("Run the wavefront gates under ThreadSanitizer on the two-thread pipeline"),
            ([.jobs[]? | select(.run_attempt == 1 and (.name | endswith("Vector row verdict (wavefront)")) and .conclusion == "success")] | length),
            ([.jobs[]? | select(.run_attempt == 1) | .steps[]? | select((.name == "Fuzz the linker with retained seeds and deterministic mutation seed" or .name == "Fuzz the ELF import with retained seeds and deterministic mutation seed" or .name == "Fuzz the assembler with retained seeds and deterministic mutation seed") and .conclusion == "success")] | length),
            ([.jobs[]? | select(.run_attempt == 1) | .steps[]? | select((.name == "Fuzz the linker override with retained seeds and deterministic mutation seed" or .name == "Fuzz the ELF import'"'"'s override with retained seeds and deterministic mutation seed") and .conclusion == "success")] | length),
            okstep("Prove entry override, crash preservation and exact-input replay"),
            okstep("Seed and fuzz the Wavefront C17 compiler with deterministic mutation seed"),
            okstep("Prove Wavefront crash preservation and exact-input replay"),
            ([.jobs[]? | select(.run_attempt == 1 and (.name | endswith("Vector row verdict (fuzz)")) and .conclusion == "success")] | length)
          ] | @tsv' "$jobfile" || printf '%s\t%s\t%s\t%s\tunread\n' "$run" "$cohort" "$phase" "$event"
done < /tmp/execution-runs.$$
rm -f /tmp/execution-runs.$$
