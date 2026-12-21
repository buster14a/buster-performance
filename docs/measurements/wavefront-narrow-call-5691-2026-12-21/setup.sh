#!/usr/bin/env bash
# Set up the #5557/#5669 work directory on benchpress: base and head worktrees, inputs.
set -euo pipefail
W=$HOME/buster-fast-bench/5669-claude
BASE=$1; HEAD=$2
mkdir -p "$W" && cd "$W"
if [ ! -d buster ]; then
  git clone -q --no-checkout "$HOME/buster-fast-bench/5673-claude/buster" buster 2>/dev/null || git clone -q --no-checkout https://github.com/buster14a/buster buster
fi
cd buster
git fetch -q https://github.com/buster14a/buster main
git fetch -q "$W/head.bundle" HEAD
git worktree prune
[ -d "$W/base" ] || git worktree add -q --detach "$W/base" "$BASE"
[ -d "$W/head" ] && git -C "$W/head" checkout -q --detach "$HEAD" || git worktree add -q --detach "$W/head" "$HEAD"
git -C "$W/base" log -1 --format='base %H %s'
git -C "$W/head" log -1 --format='head %H %s'
cd "$W"
if [ ! -d inputs ]; then
  (cd head && BUSTER_WAVEFRONT_CORPUS_SOURCE=/var/lib/buster-9700x/corpora/preprocessor-391e729af658 PATH=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$PATH bash tools/ci/fetch-wavefront.sh "$W/inputs")
fi
ls inputs
