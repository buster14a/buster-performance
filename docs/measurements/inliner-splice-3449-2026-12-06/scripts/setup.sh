#!/bin/bash
# Sets up ~/buster-fast-bench/3449-inline-claude-fable: the base commit, fetched into the verifier work's clone.
set -uo pipefail
D=~/buster-fast-bench/3449-inline-claude-fable
mkdir -p "$D" && cd "$D"
git -C ../3449-claude-fable/base fetch -q origin main && git -C ../3449-claude-fable/base rev-parse --verify -q "$1^{commit}" > base.commit && echo ok > setup.status || echo failed > setup.status
