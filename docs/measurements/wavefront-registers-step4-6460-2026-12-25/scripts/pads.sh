#!/bin/bash
# pads.sh TREE NAME: buster-wf-opt of TREE at four placements, as wf_bench --sweep builds it, into pads/NAME-PAD
S=/tmp/claude-0/s/038137940478/scratchpad/step4; mkdir -p $S/pads; cd "$1" || exit 1
C=$(sed -n "s/^buster-wf-opt compile //p" tools/wavefront/drivers.flags); L=$(sed -n "s/^buster-wf-opt link //p" tools/wavefront/drivers.flags); H=$(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags | tr '\0' ' ')
for p in ${PADS:-0 528 1584 2640}; do (o=$S/pads/$2-$p; clang $H $C -DBUSTER_WF_HOT_PAD_BYTES=$p -Isrc -c tools/wavefront/wf_opt_cc.c -o $o.o && clang -DWF_PAD_BYTES=$p -c tools/wavefront/wf_pad.c -o $o.pad.o && clang $o.pad.o $o.o -o $o $L && rm -f $o.o $o.pad.o) 2>&1 | grep -E "error" -A4 & done; wait
