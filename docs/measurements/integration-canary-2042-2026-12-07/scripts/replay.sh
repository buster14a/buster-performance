#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Replays buster#2042's native canary record with `paired canary`, off the 9700X, from this record's directory.
#   replay.sh RECORD BUSTER_CHECKOUT OUTPUT
# RECORD holds frozen/ and attempts/ (observations as observations.txt.xz, which this unpacks into OUTPUT's copy);
# BUSTER_CHECKOUT is a checkout of buster14a/buster whose tools/performance/build.sh built build/performance/paired
# and whose docs/performance holds the BMF schema the reader resolves from its working directory. OUTPUT receives
# campaign.json (the registry, from scripts/registry.sh), report.json, summary.tsv, tables.md (tables.sh), impact.txt
# (impact.sh), waiters.tsv (waiters.sh), thp.tsv (thp.sh) and regimes.tsv (regimes.sh, after the fact).
set -euo pipefail
export LC_ALL=C
record=$(cd -- "$1" && pwd -P) buster=$(cd -- "$2" && pwd -P) output=$3
mkdir -p "$output/work"
work=$(cd -- "$output/work" && pwd -P)
cp -r "$record/frozen" "$work/frozen"
cp -r "$record/attempts" "$work/attempts"
find "$work/attempts" -name '*.xz' -exec xz -d {} +
ln -sfn "$buster/docs" "$work/docs"
cd "$work"
bash "$record/scripts/registry.sh" . frozen/schedule.tsv > ../campaign.json
status=0
"$buster/build/performance/paired" canary frozen/experiment.json ../campaign.json > ../report.json || status=$?
{
    printf 'sentinel\trole\tn\tverdicts\teffect_median_pct\teffect_min_pct\teffect_max_pct\thalf_width_median_pct\thalf_width_max_pct\tlower_min_pct\tcontrol_half_width_median_pct\tcontrol_reach_max_pct\n'
    jq -r -f "$record/scripts/summarize.jq" ../report.json
} > ../summary.tsv
bash "$record/scripts/tables.sh" ../report.json ../summary.tsv > ../tables.md
bash "$record/scripts/impact.sh" . ../report.json > ../impact.txt
bash "$record/scripts/waiters.sh" . > ../waiters.tsv
bash "$record/scripts/thp.sh" . > ../thp.tsv
bash "$record/scripts/regimes.sh" ../report.json ../thp.tsv > ../regimes.tsv
echo "paired canary exit status $status"
