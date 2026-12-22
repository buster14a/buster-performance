#!/bin/bash
export S=$SCRATCH O=$SCRATCH/pads; cd /home/user/buster
mapfile -d '' -t z < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags); export Z="${z[*]}"
one() { [ $1 = base ] && T=/home/user/base-wt || T=/home/user/buster; n=$2
 C=$(sed -n 's/^buster-wf-cc compile //p' $T/tools/wavefront/drivers.flags); L=$(sed -n 's/^buster-wf-cc link //p' $T/tools/wavefront/drivers.flags)
 clang $Z $C -DBUSTER_WF_HOT_PAD_BYTES=$n -I$T/src -c $T/tools/wavefront/wf_cc.c -o $O/$1-p$n.o && clang -DWF_PAD_BYTES=$n -c $T/tools/wavefront/wf_pad.c -o $O/$1-pad$n.o && clang $O/$1-pad$n.o $O/$1-p$n.o -o $O/$1-cc-p$n $L && rm $O/$1-p$n.o $O/$1-pad$n.o || echo "FAILED $1 $n"; }
export -f one; for n in 0 528 1056 1584 2112 2640 3168 3696; do echo base $n; echo head $n; done | xargs -P 4 -L1 bash -c 'one $0 $1'; echo "sweep done $(ls $O | wc -l) at $(git rev-parse --short HEAD)"
