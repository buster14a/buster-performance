#!/usr/bin/env bash
# queue1.sh: builds, the count and the stock driver's profiles, a lock hold each.
cd ~/buster-fast-bench/5704-claude
./lock.sh ./build.sh stock stock || { echo "stock build failed"; exit 1; }
./lock.sh ./build.sh count count -DBUSTER_WF_SPELL_CENSUS || { echo "count build failed"; exit 1; }
./lock.sh ./count.sh || echo "count failed"
./lock.sh ./profile.sh raddbg 200 cycles 400009 || echo "profile failed"
./lock.sh ./profile.sh raddbg 200 instructions 1000003 || echo "profile failed"
./lock.sh ./profile.sh sqlite 600 cycles 400009 || echo "profile failed"
./lock.sh ./profile.sh sqlite 600 instructions 1000003 || echo "profile failed"
echo "queue1 done"
