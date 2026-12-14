#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=codex-3908 EXCLUSIVE_TITLE="Tier 1 profile layout" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3908
lock=$HOME/buster-fast-bench/exclusive.sh
mkdir -p evidence
for attempt in {1..120}; do
    if grep -Fq 'published as build/compiler' head-rebuild.log; then
        break
    fi
    if grep -Fq 'ninja: build stopped' head-rebuild.log; then
        exit 1
    fi
    sleep 5
done
grep -Fq 'published as build/compiler' head-rebuild.log
"$lock" timeout -k 5 80 bash fixture.sh > evidence/fixture.log 2>&1
(cd compiler && "$lock" timeout -k 5 100 build/compiler test-ir-optimize) > evidence/ir-optimize.log 2>&1
(cd compiler && "$lock" timeout -k 5 100 build/compiler test-tier1-pipeline) > evidence/tier1-pipeline.log 2>&1
bash campaign.sh prepare
bash campaign.sh cost
bash campaign.sh measure 5 9
"$lock" timeout -k 5 45 bash -c 'cc -std=c17 -O2 -Wall -Wextra -Werror analysis.c -lm -o train/analysis && train/analysis evidence/runs.tsv evidence/compile.tsv' > evidence/analysis.txt 2> evidence/analysis.log
echo 'Campaign complete.'
