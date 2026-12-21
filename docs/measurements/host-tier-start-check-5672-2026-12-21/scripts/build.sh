#!/bin/bash
# usage: build.sh   builds bin/{base,head}-cc-p{0,16,1040} from src-base and src-head, bin/same-cc-pN as a second
# copy of the base's file, and bin/wf_bench. One compiler, one command line for both arms. bin/nested-cc-pN and
# bin/moved-cc-pN are the heads of the first two runs (src-nested, src-moved), built by this script when each tree
# was src-head.
set -euo pipefail
D=~/buster-fast-bench/5672-claude
CL=~/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
mkdir -p $D/bin $D/obj
$CL --version | head -1
for name in base head; do
    for p in 0 16 1040; do
        (
            cd $D/src-$name
            $CL -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -DBUSTER_WF_HOT_PAD_BYTES=$p -Isrc -c tools/wavefront/wf_cc.c -o $D/obj/$name-p$p.o
            $CL -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start $D/obj/$name-p$p.o -o $D/bin/$name-cc-p$p
        ) > $D/obj/$name-p$p.log 2>&1 &
    done
done
(cd $D/src-head && $CL -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o $D/bin/wf_bench -lm) > $D/obj/wf_bench.log 2>&1 &
wait
for p in 0 16 1040; do
    for name in base head; do
        [ -x $D/bin/$name-cc-p$p ] || { echo "MISSING $name-cc-p$p"; cat $D/obj/$name-p$p.log; exit 1; }
    done
    cp $D/bin/base-cc-p$p $D/bin/same-cc-p$p
done
[ -x $D/bin/wf_bench ] || { echo "MISSING wf_bench"; cat $D/obj/wf_bench.log; exit 1; }
for name in base head; do
    $D/bin/wf_bench --check-placements $D/bin/$name-cc-p0 $D/bin/$name-cc-p16 $D/bin/$name-cc-p1040
done
(cd $D/bin && sha256sum base-cc-p* head-cc-p* same-cc-p* && size base-cc-p0 head-cc-p0)
readelf -SW $D/bin/head-cc-p0 | grep -E 'buster_host_start|wf_hot|wf_cold| \.text ' | cat
echo "build done"
