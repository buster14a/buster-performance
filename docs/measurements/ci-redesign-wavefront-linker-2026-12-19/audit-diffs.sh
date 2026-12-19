#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# What each redesign merge changed in the coverage contract, against its own first parent.
#   audit-diffs.sh BUSTER_CHECKOUT > coverage/diffs.txt
set -euo pipefail
checkout=${1:?BUSTER_CHECKOUT}
git() { command git -C "$checkout" "$@"; }
merges='2d855648c:#5479 Phase 1 (#5464)
b287dca36:#5482 Phase 2 (#5465)
8816c9f22:#5508 Phase 3 (#5466)
38e1874d6:#5510 Phase 3 follow-up (#5466)
2b7962afb:#5512 Phase 4 (#5467)
a724ab86e:#5516 Phase 5 (#5468)
e4a9cac6d:#5517 Phase 5 follow-up (#5468)
3ed3b8c4a:#5518 Phase 6 (#5469)'
inventory() { git show "$1:tools/ci/correctness.tests" | grep -v '^[[:space:]]*#' | sed -E 's/ \[[0-9]+ CPUs?\]$//'; }
while IFS=: read -r merge name; do
    printf '== %s (%s)\n' "$name" "$(git rev-parse "$merge")"
    printf -- '-- files changed (workflows, tests and CI tools)\n'
    git diff --stat=160 "$merge^1" "$merge" -- .github tools/ci/correctness.tests tests/ci | sed 's/^/   /'
    printf -- '-- tools/ci/correctness.tests: headings before/after and all non-comment, non-CPU-budget changes\n'
    printf '   %s -> %s headings\n' "$(git show "$merge^1:tools/ci/correctness.tests" | grep -c '^== ')" "$(git show "$merge:tools/ci/correctness.tests" | grep -c '^== ')"
    if diff <(inventory "$merge^1") <(inventory "$merge") > /dev/null; then
        printf '   no change but comments and "[N CPUs]" budgets\n'
    else
        diff <(inventory "$merge^1") <(inventory "$merge") | sed 's/^/   /' || true
    fi
    printf -- '-- workflow steps that gained continue-on-error\n'
    git diff -U40 "$merge^1" "$merge" -- .github | awk '/^[ +-] *- name:/ { step = $0 } /^\+.*continue-on-error/ { sub(/^[ +-] *- name: */, "", step); print "   " step }'
    printf -- '-- workflow step names removed without a matching added line\n'
    diff <(git diff "$merge^1" "$merge" -- .github | sed -n 's/^-[[:space:]]*- name: //p' | sort -u) \
         <(git diff "$merge^1" "$merge" -- .github | sed -n 's/^+[[:space:]]*- name: //p' | sort -u) | sed -n 's/^< /   /p' || true
    printf -- '-- workflow step names added (unique)\n'
    diff <(git diff "$merge^1" "$merge" -- .github | sed -n 's/^-.*- name: //p' | sort -u) \
         <(git diff "$merge^1" "$merge" -- .github | sed -n 's/^+.*- name: //p' | sort -u) | sed -n 's/^> /   /p' || true
done <<< "$merges"
printf '== Coverage markers in each phase diff\n'
for spec in '2d855648c:Phase 1' 'b287dca36:Phase 2' '8816c9f22:Phase 3' '38e1874d6:Phase 3 follow-up' '2b7962afb:Phase 4' 'a724ab86e:Phase 5' 'e4a9cac6d:Phase 5 follow-up' '3ed3b8c4a:Phase 6'; do
    merge=${spec%%:*}; name=${spec#*:}
    printf -- '-- %s\n' "$name"
    git diff -U0 "$merge^1" "$merge" -- .github tools/ci/correctness.tests | grep -E '^\+.*(Check constrained arenas|first-party performance|wf_gates|wf_bench|wf_fuzz|--only msan|--only tsan|BUSTER_FUZZ_ENTRY|entry_override|entry_probe|libFuzzer|stop-wavefront|stop-analyze|Analyze each Release|Compile the wavefront|nm -u|wf_cc_glibc|wavefront-inputs|BUSTER_WF_CHECK_LABELS|baseline performance|performance:|glue:)' | sed 's/^/   /' | head -120 || true
done
printf '== Phase 4: correctness inventory headings\n'
git show 2b7962afb:tools/ci/correctness.tests | grep '^== '
printf '== Phase 6: benchmark-prepare native wavefront gate and campaign inventory\n'
git show 3ed3b8c4a:.github/workflows/9700x.yml | grep -nE 'Run native wavefront gates|./build/wf_gates|Benchmark Wavefront throughput|wavefront-corpus|BENCH_WAVEFRONT' | sed 's/^/   /'
git show 3ed3b8c4a:tools/ci/campaign-inventory.tsv | grep -E 'wavefront|c030' | sed 's/^/   /'
