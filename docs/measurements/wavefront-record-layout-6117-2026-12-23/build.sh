#!/bin/bash
# One hold: both trees' buster-wf-cc at the eight standard pads, and the head's wf_bench.
set -e
cd ~/buster-fast-bench/6117-claude
C=$(ls -d ~/.cache/buster/benchpress-clang/*/ | head -1)bin/clang
$C --version | head -1
mapfile -d '' -t zen5 < <(cd head && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
echo "${zen5[@]}"; [ ${#zen5[@]} -gt 5 ]
mkdir -p bin
$C -O2 -Wall -Wextra -Werror head/tools/wavefront/wf_bench.c -o bin/wf_bench -lm
one() {
  arm=$1 n=$2
  read -r -a compile < <(sed -n 's/^buster-wf-cc compile //p' $arm/tools/wavefront/drivers.flags)
  read -r -a link < <(sed -n 's/^buster-wf-cc link //p' $arm/tools/wavefront/drivers.flags)
  $C "${zen5[@]}" "${compile[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$n -I$arm/src -c $arm/tools/wavefront/wf_cc.c -o bin/$arm-p$n.o
  $C -DWF_PAD_BYTES=$n -c $arm/tools/wavefront/wf_pad.c -o bin/$arm-pad$n.o
  $C bin/$arm-pad$n.o bin/$arm-p$n.o -o bin/$arm$n "${link[@]}"
}
pads="0 528 1056 1584 2112 2640 3168 3696"
for arm in base head; do for n in $pads; do while (( $(jobs -rp | wc -l) >= 8 )); do wait -n; done; one $arm $n & done; done
while (( $(jobs -rp | wc -l) > 0 )); do wait -n; done
rm -f bin/*.o
bin/wf_bench --check-placements $(printf 'bin/base%s ' $pads) ::: $(printf 'bin/head%s ' $pads) || echo "placements exit $?"
sha256sum bin/*
echo built
