#!/bin/bash
# build1.sh ARM PAD: buster-wf-opt as docs/commands/wavefront.md builds it, at one placement of the guide's sweep, stripped
S=/tmp/claude-0/s/230743374866/scratchpad; a=$1; n=$2; T=$([ $a = main ] && echo /home/user/wt-main || echo /home/user/buster); cd $T || exit 1
mapfile -d '' -t zen5 < $S/zen5.flags; o=$S/ab/bin/$a-$n
clang -O3 "${zen5[@]}" -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -fno-pie -DBUSTER_WF_HOT_PAD_BYTES=$n -Isrc -c tools/wavefront/wf_opt_cc.c -o $o.o &&
clang -DWF_PAD_BYTES=$n -c tools/wavefront/wf_pad.c -o $o.pad.o &&
clang $o.pad.o $o.o -o $o -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start
r=$?; rm -f $o.o $o.pad.o; echo "$a $n $r"
