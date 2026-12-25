#!/bin/bash
# build.sh NAME TREE: buster-wf-cc of TREE that writes exact block counts, as $S/pgo/NAME. px.py has wf_sys_exit write them first.
S=/tmp/claude-0/s/828884553907/scratchpad; . $S/env.sh; t=$1; T=$2; R=$S/pgo/t-$t; rm -rf $R $S/pgo/$t; mkdir -p $R; (cd $T && tar cf - src tools/wavefront) | tar xf - -C $R; python3 $S/pgo/px.py $R | tail -1
sed -i 's/^int __llvm_profile_write_file(void);$//;/__llvm_profile_write_file();/d' $R/tools/wavefront/wf_cc_start.c
mapfile -d '' -t host < <(cd $T && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags); c=$(sed -n "s/^buster-wf-cc compile //p" $R/tools/wavefront/drivers.flags)
clang "${host[@]}" $c -Wno-everything -fprofile-generate -I$R/src $R/tools/wavefront/wf_cc.c -o $S/pgo/$t -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info 2>&1 | tail -3 | cut -c1-300
for u in raddbg sqlite3 radbin lnk musl ctest lua33; do $S/pgo/run.sh $t $u 2>&1 | tail -2 | cut -c1-200; done
