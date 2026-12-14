#!/usr/bin/env bash
# chain2.sh: after build2 (the oracle layouts' links and checks), the timed rounds (exp2) and the IBS samples (ibs1).
. $(dirname $0)/common.sh
cd $W
while [ ! -e build2.done ]; do sleep 10; done
if grep -q -E "failed|exit [1-9]" build2.out; then echo "build2 failed" > chain2.log; exit 1; fi
echo "$(date -u +%FT%TZ) build2 ok" > chain2.log
EVENTS=cycles:u,instructions:u,ic_cache_fill_l2:u,ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u ./rounds.sh exp2 10 base head baseH1 headH1 baseH1000 headH1000 baseH100000 headH100000 > exp2.nohup 2>&1 &
./run.sh ibs1 900 ./ibs.sh ibs1 10 base head baseH1000 headH1000 &
wait
echo "$(date -u +%FT%TZ) done" >> chain2.log
