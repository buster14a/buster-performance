#!/usr/bin/env bash
set -euo pipefail
series=$(cd "$(dirname "$0")" && pwd)/series.json
repo=$(git -C "${1:?give the Buster clone and a new worktree path}" rev-parse --show-toplevel)
output=$(realpath -m "${2:?give a new worktree path}")
base=a86d7d8aaef9a7c14763f084865cd48491c21cd7
git -C "$repo" fetch --quiet --no-tags origin "$base"
git -C "$repo" worktree add --detach "$output" "$base"
cd "$output"
while read -r number head; do
    git fetch --quiet --no-tags origin "$head"
    from=$(git merge-base "$base" "$head")
    git diff --binary "$from" "$head" | git apply --3way --index
    printf 'Applied PR %s at %s\n' "$number" "$head"
done < <(python3 -c 'import json,sys; [print(x["number"], x["head"]) for x in json.load(open(sys.argv[1]))]' "$series")
tree=$(git write-tree)
test "$tree" = 5645f729344140853e4b4baa1e3223ef3e5fde72
printf 'Combined tree %s\n' "$tree"
