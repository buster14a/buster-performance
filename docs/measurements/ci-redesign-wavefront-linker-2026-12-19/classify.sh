#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# The redesign phase each collected run tested:
#   classify.sh RAW BUSTER_CHECKOUT > phases.tsv
#
# Phase labels: 1 #5479 (#5464), 2 #5482 (#5465), 3 #5508/#5510 (#5466),
# 4 #5512 (#5467), 5 #5516 (#5468), 6 #5518 (#5469). Merge-queue candidates
# are classified by ancestry where the checkout has their commit; other runs
# by creation time against each merge's HTTP merged-at timestamp. A redesign
# pull request's own branch run is "x" and left out.
set -euo pipefail
raw=${1:?RAW} checkout=${2:?BUSTER_CHECKOUT}
merges=(2d855648c b287dca36 8816c9f22 38e1874d6 2b7962afb a724ab86e 3ed3b8c4a)
phases=(1 2 3 3 4 5 6)
times=(2026-12-18T19:44:58Z 2026-12-18T21:07:36Z 2026-12-19T08:04:57Z 2026-12-19T08:30:14Z 2026-12-19T09:04:28Z 2026-12-19T11:12:58Z 2026-12-19T12:48:26Z)
branches='^(ci-5464-phase1|agy/ci-5465-buster-ld-target|claude/upbeat-gates-jxpyry|issue5467_fix|opencode/5468-ci-fuzz|opencode/5469-ci-wavefront-benchpress)$'
printf 'run\tphase\tmethod\n'
cat "$raw"/*/runs-*.json | jq -r '.[] | [.id, .event, .head_sha, .created_at, .head_branch] | @tsv' | sort -u | while IFS=$'\t' read -r run event sha created branch; do
    if [[ "$event" == pull_request && "$branch" =~ $branches ]]; then
        printf '%s\tx\tphase-branch\n' "$run"
        continue
    fi
    if [[ "$event" == merge_group ]] && git -C "$checkout" cat-file -e "$sha^{commit}" 2> /dev/null; then
        phase=0
        for i in "${!merges[@]}"; do
            if git -C "$checkout" merge-base --is-ancestor "${merges[$i]}" "$sha"; then phase=${phases[$i]}; fi
        done
        printf '%s\t%s\tancestry\n' "$run" "$phase"
        continue
    fi
    phase=0
    for i in "${!times[@]}"; do
        if [[ ! "$created" < "${times[$i]}" ]]; then phase=${phases[$i]}; fi
    done
    printf '%s\t%s\tcreated\n' "$run" "$phase"
done
