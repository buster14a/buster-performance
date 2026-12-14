#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# The redesign phase each collected run tested:
#
#   classify.sh RAW BUSTER_CHECKOUT > phases.tsv
#
# Columns: run phase method. phase counts the redesign merges the run's code
# contained, 0 to 5 (Phase 1 and Phase 2 merged 17 minutes apart, so no
# cohort holds Phase 1 alone):
#   1c4f2307 #4541 Phase 1   2026-12-08T20:22:55Z
#   80e4fa4d #4546 Phase 2   2026-12-08T20:40:00Z
#   8eead783 #5078 Phase 3   2026-12-14T13:55:54Z
#   72c4848f #5090 Phase 4   2026-12-14T16:07:22Z
#   66346560 #5112 Phase 5   2026-12-14T20:22:36Z
# method "ancestry": a merge-queue candidate whose commit the checkout has
# (every merged candidate: main is fast-forwarded to it); phase is the number
# of those merges that are its ancestors. A candidate behind a phase's pull
# request in the queue contains that phase before it merges.
# method "created": any other run, by its creation time against the merges;
# a pull request's run tests its branch merged into main as it was then.
# method "phase-branch": a pull request run of a redesign pull request's own
# branch, which tested that phase before it merged; phase "x", left out of
# every cohort.
set -euo pipefail
raw=${1:?RAW} checkout=${2:?BUSTER_CHECKOUT}
merges=(1c4f2307 80e4fa4d 8eead783 72c4848f 66346560)
times=(2026-12-08T20:22:55Z 2026-12-08T20:40:00Z 2026-12-14T13:55:54Z 2026-12-14T16:07:22Z 2026-12-14T20:22:36Z)
branches='^(ci/phase1-reliability-retries|ci/phase2-parallel-glue-policy-costs-polling|claude/sleepy-carson-cf520i|claude/dreamy-wozniak-a7j77x|claude/fervent-pascal-yzpbx5)$'
printf 'run\tphase\tmethod\n'
cat "$raw"/*/runs-*.json | jq -r '.[] | [.id, .event, .head_sha, .created_at, .head_branch] | @tsv' | sort -u | while IFS=$'\t' read -r run event sha created branch; do
    if [[ "$event" == pull_request && "$branch" =~ $branches ]]; then
        printf '%s\tx\tphase-branch\n' "$run"
        continue
    fi
    if [[ "$event" == merge_group ]] && git -C "$checkout" cat-file -e "$sha^{commit}" 2> /dev/null; then
        phase=0
        for merge in "${merges[@]}"; do
            if git -C "$checkout" merge-base --is-ancestor "$merge" "$sha"; then phase=$((phase + 1)); fi
        done
        printf '%s\t%s\tancestry\n' "$run" "$phase"
        continue
    fi
    phase=0
    for stamp in "${times[@]}"; do
        if [[ ! "$created" < "$stamp" ]]; then phase=$((phase + 1)); fi
    done
    printf '%s\t%s\tcreated\n' "$run" "$phase"
done
