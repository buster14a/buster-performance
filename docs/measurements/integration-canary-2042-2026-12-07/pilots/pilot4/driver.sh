#!/usr/bin/env bash
# buster#2042: the relinked Lua programs check (one acquisition), then pilot 4 (one acquisition per attempt).
set -uo pipefail
cd ~/buster-fast-bench/2042-claude
export EXCLUSIVE_OWNER=claude-2042
export EXCLUSIVE_TITLE="buster#2042 integration canary: relinked Lua check (one short hold)"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2042
~/buster-fast-bench/exclusive.sh timeout --kill-after=5s 120s bash scripts/host-relink.sh > host-relink.log 2>&1
echo "host-relink status=$?" >> host-relink.log
grep -q "host-relink status=0" host-relink.log || exit 1
mkdir pilot4
for l in bundle host-preparation inputs lua preparation trees; do ln -s ../$l pilot4/$l; done
cp -a scripts pilot4/scripts
mkdir pilot4/frozen
cp frozen/expected.tsv frozen/host-identity frozen/host-identity.txt frozen/profile_order.h.sha256 frozen/sides.tsv frozen/suite.sh frozen/canary_exit.c pilot4/frozen/
bash pilot4/scripts/freeze.sh pilot4 1 1 > pilot4/freeze.log 2>&1 || { echo freeze-failed >> pilot4/freeze.log; exit 1; }
printf "order\tkind\ttrial\ttarget\n1\tslowdown\t1\tlua-arithmetic\n2\taa\t1\t-\n3\tslowdown\t1\tsqlite-object\n" > pilot4/frozen/schedule.tsv
CANARY_LEASE_PREFIX=lease-2042-pilot4 CANARY_PAUSE=20 bash pilot4/scripts/campaign.sh pilot4/frozen/schedule.tsv > pilot4/campaign.log 2>&1
