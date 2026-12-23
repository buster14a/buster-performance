#!/bin/bash
# Builds base (merge base) and head at eight pads, a wf_bench with 4 copies an arm, and checks placements and objects.
set -eu; cd ~/buster-fast-bench/5968-claude
rm -rf out; mkdir -p out/base out/head
CLANG=$(ls -d ~/.cache/buster/benchpress-clang/*/bin/clang 2>/dev/null | tail -1); CLANG=${CLANG:-$(find ~/.cache/buster/benchpress-clang -name clang -path '*bin*' | head -1)}
$CLANG --version | head -1
mapfile -d '' -t zen5 < <(cd head && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
pads="0 528 1056 1584 2112 2640 3168 3696"
one() { arm=$1; n=$2
  read -r -a compile < <(sed -n 's/^buster-wf-cc compile //p' $arm/tools/wavefront/drivers.flags)
  read -r -a link < <(sed -n 's/^buster-wf-cc link //p' $arm/tools/wavefront/drivers.flags)
  mkdir -p out/$arm/p$n
  $CLANG "${zen5[@]}" "${compile[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$n -I$arm/src -c $arm/tools/wavefront/wf_cc.c -o out/$arm/p$n.o
  $CLANG -DWF_PAD_BYTES=$n -c $arm/tools/wavefront/wf_pad.c -o out/$arm/pad$n.o
  $CLANG out/$arm/pad$n.o out/$arm/p$n.o -o out/$arm/p$n/buster-wf-cc "${link[@]}"; }
for n in $pads; do one base $n & one head $n & [ $(jobs -r | wc -l) -ge 8 ] && wait; done; wait
sed 's/"--copies", "1"/"--copies", "4"/' -i head/tools/wavefront/wf_bench_corpora.c
$CLANG -O2 head/tools/wavefront/wf_bench.c -o out/wf_bench -lm; git -C head checkout -q tools/wavefront/wf_bench_corpora.c
size out/*/p0/buster-wf-cc
out/wf_bench --check-placements $(printf 'out/base/p%s/buster-wf-cc ' $pads) ::: $(printf 'out/head/p%s/buster-wf-cc ' $pads) || true
