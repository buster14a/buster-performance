#!/bin/bash
# After the gate: the stages, then more holds of the rows without compressed sections: more.sh FIRST LAST
cd $HOME/buster-fast-bench/5847-claude || exit 1
until [ -e results/gate.done ]; do sleep 0.5; done
for i in hello sqlite self cpp; do scripts/hold.sh stages-$i scripts/stages.sh $i 400; done
for hold in $(seq $1 $2); do
    scripts/hold.sh gate-cpp-$hold scripts/gate.sh gate cpp $hold 1500 none "0"
    scripts/hold.sh gate-sqlite-$hold scripts/gate.sh gate sqlite $hold 3000 none "0"
    scripts/hold.sh gate-self-$hold scripts/gate.sh gate self $hold 1500 none "0"
done
touch results/more.done
