#!/bin/bash
# Builds the coordinator's states file from a checkout's origin/main as tools/ci/nightly.sh's load_states does.
# Usage: states.sh REPO TOOL OUT
set -euo pipefail
repo=$1 tool=$2 states=$3
workers=$(mktemp -d)
epoch=$(git -C "$repo" log --first-parent --diff-filter=A --format=%H origin/main -- tools/ci/nightly.c | tail -n 1)
: > "$states"
started=false
while read -r commit parent committed; do
    [ "$commit" = "$epoch" ] && started=true
    if [ "$started" = true ]; then
        printf 'state\t%s\t%s\t%s\n' "$commit" "$parent" "$committed" >> "$states"
        blob=$(git -C "$repo" rev-parse "$commit:tools/ci/nightly.c" 2> /dev/null) || blob=''
        if [ -n "$blob" ]; then
            if [ ! -f "$workers/$blob.tsv" ]; then
                git -C "$repo" cat-file blob "$blob" | "$tool" worker-window > "$workers/$blob.tsv"
            fi
            cat "$workers/$blob.tsv" >> "$states"
        else
            printf 'worker-window\t-\t-\n' >> "$states"
        fi
        if [ "$parent" != - ]; then
            git -C "$repo" diff --no-renames --name-only "$parent" "$commit" | sed 's/^/path\t/' >> "$states"
        fi
    fi
done < <(git -C "$repo" log --first-parent --reverse --format='%H %P %ct' origin/main | awk '{ if (NF == 2) print $1, "-", $2; else print $1, $2, $NF }')
rm -rf "$workers"
echo "epoch $epoch"
