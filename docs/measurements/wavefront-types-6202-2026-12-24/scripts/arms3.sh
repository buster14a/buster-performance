#!/bin/bash
# arms3.sh OUT ARM:TREE...: every arm at four pads, as the sweep builds them
S=/tmp/claude-0/s/828884553907/scratchpad; . $S/env.sh; O=$1; shift; rm -rf $O; mkdir -p $O
mapfile -d '' -t host < <(BUSTER_HOST_ARCH=znver5 /home/user/main-wt/build.sh print-host-flags)
one() { local a=$1 R=$2 p=$3; c=$(sed -n "s/^buster-wf-cc compile //p" $R/tools/wavefront/drivers.flags); l=$(sed -n "s/^buster-wf-cc link //p" $R/tools/wavefront/drivers.flags)
  clang -c -DWF_PAD_BYTES=$p $R/tools/wavefront/wf_pad.c -o $O/pad$p.$a.o && clang "${host[@]}" $c -DBUSTER_WF_HOT_PAD_BYTES=$p -I$R/src $O/pad$p.$a.o $R/tools/wavefront/wf_cc.c -o $O/$a-p$p $l || echo "FAILED $a $p"; }
n=0; for p in 0 528 1056 1584; do for x in "$@"; do one ${x%%:*} ${x#*:} $p & n=$((n+1)); [ $((n%4)) = 0 ] && wait; done; done; wait; rm -f $O/*.o; ls $O | tr '\n' ' '
