#!/bin/bash
# mk.sh NAME TREE [ARM...]: buster-wf-opt of TREE with these ideas at four placements, into pads/NAME-PAD
S=/tmp/claude-0/s/038137940478/scratchpad/step4; W=/dev/shm/arm-$1; rm -rf $W; mkdir -p $W/build; (cd $2; git ls-files -z build.sh src tools cmake | xargs -0 cp --parents -t $W 2>/dev/null); n=$1; shift 2; [ $# = 0 ] || python3 $S/arms/arm.py $W "$@" || exit 1; $S/pads.sh $W $n; ls $S/pads | grep -c "^$n-"
