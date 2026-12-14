#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=codex-2826 EXCLUSIVE_TITLE="Link and verify local live-value forwarding at four program placements" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
"$HOME/buster-fast-bench/exclusive.sh" timeout 360 bash make-placements.sh
"$HOME/buster-fast-bench/exclusive.sh" timeout 160 taskset -c 2 python3 verify-placements.py > placements/verification.tsv
test "$(wc -l < placements/verification.tsv)" = 49
bash time-placements.sh
