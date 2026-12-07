#!/usr/bin/env bash
# buster#2042: starts the frozen campaign once pilot 4 (driver pid 3745279) has ended.
cd ~/buster-fast-bench/2042-claude
while kill -0 3745279 2>/dev/null; do sleep 10; done
date -u +%FT%TZ > campaign-started
CANARY_PAUSE=20 bash scripts/campaign.sh frozen/schedule.tsv
