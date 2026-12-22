#!/usr/bin/env bash
# The guide's eight placements of base and head, with the benchmark toolchain.
. ~/buster-fast-bench/6048-claude/scripts/env.sh; cd "$D"; mkdir -p bin out
one() { arm=$1; n=$2; C=$CL/bin/clang; mapfile -d '' -t z < flags0
  read -r -a c < <(sed -n 's/^buster-wf-cc compile //p' $arm/tools/wavefront/drivers.flags); read -r -a l < <(sed -n 's/^buster-wf-cc link //p' $arm/tools/wavefront/drivers.flags)
  $C "${z[@]}" "${c[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$n -I$arm/src -c $arm/tools/wavefront/wf_cc.c -o bin/$arm-$n.o && $C -DWF_PAD_BYTES=$n -c $arm/tools/wavefront/wf_pad.c -o bin/$arm-pad$n.o && $C bin/$arm-pad$n.o bin/$arm-$n.o -o bin/$arm-cc-p$n "${l[@]}" && rm bin/$arm-$n.o bin/$arm-pad$n.o || echo "FAILED $arm $n"; }
export -f one; export CL
$CL/bin/clang -O2 head/tools/wavefront/wf_bench.c -o bin/wf_bench -lm
for n in $PADS; do echo base $n; echo head $n; done | xargs -P 8 -L1 bash -c 'one $0 $1'
bin/wf_bench --check-placements $(printf 'bin/base-cc-p%s ' $PADS) ::: $(printf 'bin/head-cc-p%s ' $PADS)
echo "check $?"; sha256sum bin/*-cc-p* > out/sums; ls bin | wc -l
