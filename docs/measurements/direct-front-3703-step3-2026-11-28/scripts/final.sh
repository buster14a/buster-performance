#!/bin/bash
# final.sh: the as-built front's readings in the order they are wanted, each run a hold of the lock: its stage
# counters twice, a base run beside them, its by-function profile, the small units, then the variants (the scan's
# step at 64 and 512 blocks, the rare part without its plain path).
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
./lock.sh "build hf" ./mk.sh hf tree-head6 > results/f1-build-hf.log 2>&1
./stage.sh f1 1 hf base
./prof.sh hf cycles > results/prof-hf.out 2>&1
./stage.sh f2 1 hf base
./small.sh f1 1 base hf
touch results/final-core.done
EXTRA_FLAGS=-DBUSTER_FSCAN_STEP_BLOCKS=64u ./lock.sh "build h6s64" ./mk.sh h6s64 tree-head6 > results/f3-build-h6s64.log 2>&1
EXTRA_FLAGS=-DBUSTER_FSCAN_STEP_BLOCKS=512u ./lock.sh "build h6s512" ./mk.sh h6s512 tree-head6 > results/f3-build-h6s512.log 2>&1
EXTRA_FLAGS=-DBUSTER_FSCAN_PLAIN_OFF ./lock.sh "build h6np" ./mk.sh h6np tree-head6 > results/f3-build-h6np.log 2>&1
./stage.sh f3 1 h6s64 h6s512 h6np hf
./prof.sh hf instructions > results/prof-hf-i.out 2>&1
./small.sh f2 1 base hf
touch results/final.done
