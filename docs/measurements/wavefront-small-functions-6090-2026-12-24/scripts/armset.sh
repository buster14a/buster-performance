#!/bin/bash
# armset.sh SHIP NAME=ROWS-LOOP-COST-FEW-ONCE...: for each rule in the small tree: the Zen 5 build SHIP/bin/NAME-p0 and the four programs SHIP/prog/NAME.*
set -e; s=$1; shift; B=/home/user/w/bench2; $B/rules.sh $s "$@" > /dev/null; T=/home/user/w/ruletree
mapfile -d '' -t host < <(cd $T && BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
for a in "$@"; do n=${a%%=*}; IFS=- read r l c f k <<< "${a#*=}"; (cd $T && clang -O1 "${host[@]}" -fno-strict-aliasing -Wno-everything -fno-pie -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_opt_cc.c -o /home/user/w/s2out/rule-$n -DR_ROWS=$r -DR_LOOP=$l -DR_COST=$c -DR_FEW=$f -DR_CALL=${k:-12}) & [ $(jobs -r | wc -l) -ge 4 ] && wait -n; done; wait
for a in "$@"; do n=${a%%=*}; $B/build-all.sh $s $n /home/user/w/s2out/rule-$n & [ $(jobs -r | wc -l) -ge 3 ] && wait -n; done; wait
