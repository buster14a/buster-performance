#!/bin/bash
# layout.sh TREE NAME [PAD]: builds buster-wf-cc and buster-wf-opt of a buster checkout at one of the sweep's pads, as wf_bench --sweep
# does, and writes their functions' addresses to NAME.cc and NAME.opt. Have the pinned clang first in PATH.
T=$1; N=$(realpath -m "$2"); pad=${3:-528}; F=tools/wavefront/drivers.flags; W=$(mktemp -d)
cd "$T" || exit 1
H=$(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags | tr '\0' ' ')
one() {
    clang $H $(sed -n "s/^buster-wf-$1 compile //p" $F) -DBUSTER_WF_HOT_PAD_BYTES=$pad -Isrc -c tools/wavefront/$2 -o $W/$1.o &&
    clang -DWF_PAD_BYTES=$pad -c tools/wavefront/wf_pad.c -o $W/$1.pad.o &&
    clang $W/$1.pad.o $W/$1.o -o $W/$1 $(sed -n "s/^buster-wf-$1 link //p" $F) && nm -n -S $W/$1 | grep -i " t " > "$N.$1"
}
one cc wf_cc.c & one opt wf_opt_cc.c & wait
rm -r $W
