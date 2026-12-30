#!/usr/bin/env bash
# pads9.sh: m9 at four placements, linked in three ways from one object each: as shipped, without the protected pages (m9n) and with lld's -z relro (m9r); and main (mn21)
. /root/w.env; CL=$(ls -d ~/.cache/buster/toolchain/*/llvm-*/bin/clang | head -1); T=/dev/shm/h.m9; cd $T || exit 1
grep -v "wf_protected\|wf_cc_protected\|^ASSERT\|ADDR(.got)\|buster-cc's protected\|What glibc's start\|them read-only" src/buster/app/cc.ld > /root/w/cc_n.ld
mapfile -d '' -t H < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags 2>/dev/null); F=$(sed -n "s/^buster-cc compile //p" src/buster/app/drivers.flags); L=$(sed -n "s/^buster-cc link //p" src/buster/app/drivers.flags)
for p in 0 1056 2112 3168; do O=/root/w/tmp9; mkdir -p $O $W/bin/{m9,m9n,m9r}+$p; $CL -c -DWF_PAD_BYTES=$p src/buster/tools/dev/pad.c -o $O/pad.o && $CL "${H[@]}" $F -DBUSTER_WF_HOT_PAD_BYTES=$p -Isrc -c src/buster/app/cc.c -o $O/cc.o || exit 1
 $CL "${H[@]}" $O/pad.o $O/cc.o -o $W/bin/m9+$p/buster-cc $L && $CL "${H[@]}" $O/pad.o $O/cc.o -o $W/bin/m9n+$p/buster-cc ${L/src\/buster\/app\/cc.ld//root/w/cc_n.ld} && $CL "${H[@]}" $O/pad.o $O/cc.o -o $W/bin/m9r+$p/buster-cc $(echo $L | sed 's|src/buster/app/cc.ld|/root/w/cc_n.ld|; s/-Wl,-z,norelro//') && echo "m9 $p ok"; rm -f $O/*.o; done
JOBS=1 $W/tools/padbuild.sh /dev/shm/t.mn21 mn21 0 1056 2112 3168
