#!/bin/bash
# The gate's holds: gate-all.sh TAG HOLDS HEAD-COMMIT
cd $HOME/buster-fast-bench/5847-claude || exit 1
until [ -e results/head-$3.done ]; do sleep 0.5; done
for hold in $(seq 1 $2); do
    scripts/hold.sh $1-hello-$hold scripts/gate.sh $1 hello $hold 2000 none "0 1"
    scripts/hold.sh $1-cpp-$hold scripts/gate.sh $1 cpp $hold 250 none "0 1"
    scripts/hold.sh $1-sqlite-$hold scripts/gate.sh $1 sqlite $hold 600 "none zl zs" "0"
    scripts/hold.sh $1-self-$hold scripts/gate.sh $1 self $hold 400 "none zl zs" "0"
done
touch results/$1.done
