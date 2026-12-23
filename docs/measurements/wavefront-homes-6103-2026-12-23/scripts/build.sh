#!/bin/bash
# build.sh cc|b1 NAME PAD TREE: buster-wf-opt, or wf_opt_b1_test, at one placement: the guide's two knobs with the same value. Stripped of debug information.
S=${WORK:?a directory with the inputs, the builds and zen5.flags}; k=$1; a=$2; n=$3; cd $4 || exit 1; mapfile -d '' -t zen5 < $S/zen5.flags; o=$S/fin/bin/$k-$a-$n
case $k in
  cc) clang -O3 "${zen5[@]}" -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -fno-pie -DBUSTER_WF_HOT_PAD_BYTES=$n -Isrc -c tools/wavefront/wf_opt_cc.c -o $o.o && clang -DWF_PAD_BYTES=$n -c tools/wavefront/wf_pad.c -o $o.pad.o &&
      clang $o.pad.o $o.o -o $o -static -Wl,--build-id=none -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start;;
  b1) clang -O3 "${zen5[@]}" -fno-strict-aliasing -DNDEBUG -g -w -DBUSTER_WF_HOT_PAD_BYTES=$n -Isrc -Itools/wavefront -c tools/wavefront/wf_opt_b1_test.c -o $o.o && clang -DWF_PAD_BYTES=$n -c tools/wavefront/wf_pad.c -o $o.pad.o && clang $o.pad.o $o.o -o $o -lm;;
esac && strip -g $o; echo "$k $a $n exit $?"; rm -f $o.o $o.pad.o
