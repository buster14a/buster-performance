S=$1; arm=$2; n=$3; cd $S
mapfile -d '' -t zen5 < <(cd head && BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
read -r -a compile < <(sed -n 's/^buster-wf-cc compile //p' $arm/tools/wavefront/drivers.flags)
read -r -a link < <(sed -n 's/^buster-wf-cc link //p' $arm/tools/wavefront/drivers.flags)
clang "${zen5[@]}" "${compile[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$n -I$arm/src -c $arm/tools/wavefront/wf_cc.c -o ab/$arm-p$n.o &&
clang -DWF_PAD_BYTES=$n -c $arm/tools/wavefront/wf_pad.c -o ab/$arm-pad$n.o &&
clang ab/$arm-pad$n.o ab/$arm-p$n.o -o ab/$arm-cc-p$n "${link[@]}" || echo FAIL $arm $n
