#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# buster#2042's queue impact from the trials' own receipts: everyone waiting for the 9700X's lock when a trial took it
# (waiters-before, delayed by the whole hold) and when it released it (waiters-after), with how long they had waited.
#   waiters.sh ROOT > waiters.tsv   (attempt, phase, seconds waited so far, user, kind, command)
# kind is ci for the runner's hooks (user buster-github-runner), canary for this campaign's own wrapper, else session.
set -euo pipefail
export LC_ALL=C
root=$1
printf 'attempt\tphase\twaited_s\tuser\tkind\tcommand\n'
for attempt in "$root"/attempts/*/; do
    name=$(basename "$attempt")
    for phase in before after; do
        file="$attempt/waiters-$phase"
        [[ -f "$file" ]] || continue
        while IFS=$'\t' read -r seconds user command; do
            [[ -n "$seconds" ]] || continue
            kind=session
            if [[ "$user" == buster-github-runner ]]; then kind=ci; fi
            if [[ "$command" == *2042-claude* ]]; then kind=canary; fi
            printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$name" "$phase" "$seconds" "$user" "$kind" "$command"
        done < "$file"
    done
done
