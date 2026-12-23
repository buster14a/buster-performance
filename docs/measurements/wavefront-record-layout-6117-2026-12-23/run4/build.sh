#!/bin/bash
# Both trees' buster-wf-cc (DRIVER-ARMPAD: cc-base0) and buster-wf-opt (opt-base0) at the eight standard pads, and the head's wf_bench.
set -e
cd ~/buster-fast-bench/6189b-claude
C=$(ls -d ~/.cache/buster/benchpress-clang/*/ | head -1)bin/clang
$C --version | head -1
mapfile -d '' -t zen5 < <(cd head && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags); [ ${#zen5[@]} -gt 5 ]
mkdir -p bin; $C -O2 -Wall -Wextra -Werror head/tools/wavefront/wf_bench.c -o bin/wf_bench -lm
one() {
  d=$1 arm=$2 n=$3
  if [ $d = cc ]; then src=wf_cc.c
    read -r -a compile < <(sed -n 's/^buster-wf-cc compile //p' $arm/tools/wavefront/drivers.flags)
    read -r -a link < <(sed -n 's/^buster-wf-cc link //p' $arm/tools/wavefront/drivers.flags)
  else src=wf_opt_cc.c
    compile=(-O3 -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -fno-pie)
    link=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start)
  fi
  o=bin/$d-$arm$n
  $C "${zen5[@]}" "${compile[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$n -I$arm/src -c $arm/tools/wavefront/$src -o $o.o
  $C -DWF_PAD_BYTES=$n -c $arm/tools/wavefront/wf_pad.c -o $o.pad.o
  $C $o.pad.o $o.o -o $o "${link[@]}"
}
pads="0 528 1056 1584 2112 2640 3168 3696"
for d in cc opt; do for arm in base head; do for n in $pads; do while (( $(jobs -rp | wc -l) >= 8 )); do wait -n; done; one $d $arm $n & done; done; done
while (( $(jobs -rp | wc -l) > 0 )); do wait -n; done
rm -f bin/*.o
for d in cc opt; do bin/wf_bench --check-placements $(printf "bin/$d-base%s " $pads) ::: $(printf "bin/$d-head%s " $pads) || echo "$d placements exit $?"; done
sha256sum bin/*; echo built
