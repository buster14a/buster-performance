#!/bin/bash
# variants22.sh: vD = 6c1f88af9 with the chain's last four actions in weakref's test and the -Wgcc-compat check behind
# the definition's function_params test (main-wt's working tree), built as zen5-build.sh builds the G2 binaries.
W=/home/user/buster/build/wt-trial4645
OUT=/home/user/buster/build/selfhost-4252/bin22
for v in ${VARIANTS:-vD}; do
    git -C $W checkout -q 6c1f88af9 -- . && git -C $W checkout -q --detach 6c1f88af9 || exit 1
    git -C $W apply $OUT/$v.patch || exit 1
    /home/user/buster/build/selfhost-4252/zen5-build.sh $W > $OUT/$v-build.log 2>&1 || { echo "$v build failed"; tail -30 $OUT/$v-build.log; exit 1; }
    cp --reflink=never $W/build/compiler $OUT/$v
    echo "$v $(sha256sum < $OUT/$v | cut -c1-64)"
done
