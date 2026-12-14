#!/usr/bin/env bash
# chain3.sh: after exp2, the loop-first (profile-free) layouts' links and checks (build3), then their timed rounds (exp3)
# beside base and head.
. $(dirname $0)/common.sh
cd $W
while [ ! -e exp2/done ]; do sleep 10; done
./run.sh build3 1500 ./build.sh variants3.txt
if grep -q -E "failed|exit [1-9]" build3.out; then echo "build3 failed" > chain3.log; exit 1; fi
echo "$(date -u +%FT%TZ) build3 ok" > chain3.log
EVENTS=cycles:u,instructions:u,ic_cache_fill_l2:u,ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u ./rounds.sh exp3 8 base head baseS headS
echo "$(date -u +%FT%TZ) done" >> chain3.log
