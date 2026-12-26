#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
if [ ! -f sweep/manifest ]; then
    bash scripts/hold.sh sweep-build 225 sweep-build
fi
cd sweep
printf '%s\n' codex-5620-6b2f7b76 "Wavefront #5620 B2 column converter (-O2 sweep)" https://github.com/buster14a/buster/issues/5620 >owner
export BUSTER_SWEEP_LOCK="$PWD/../scripts/sweep-lock.sh"
exec ./wf_bench --sweep run . >>run.log 2>&1
