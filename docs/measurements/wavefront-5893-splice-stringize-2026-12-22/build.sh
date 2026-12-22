# one arm+placement: build.sh ARM TREE N
CL=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang; O=$S/tm; a=$1; n=$3; cd $2
F="-O3 $(tr "\n" " " < $S/tm/z5) -fno-strict-aliasing -mllvm -enable-ipra -mllvm -phi-node-folding-threshold=8 -mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100 -fno-pie"
$CL $F -DBUSTER_WF_HOT_PAD_BYTES=$n -Isrc -c tools/wavefront/wf_cc.c -o $O/$a-$n.o && $CL -O2 -DWF_PAD_BYTES=$n -c tools/wavefront/wf_pad.c -o $O/pad-$a-$n.o && $CL -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start $O/pad-$a-$n.o $O/$a-$n.o -o $O/$a-$n || echo "FAIL $a $n"
