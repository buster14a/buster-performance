#!/bin/bash
# variants5.sh: znver5 Release compilers (the zen5 bundle's settings) at commits along part 2 (#4252), built in
# build/wt-head one after another, into build/g2-4252/bin5/NN-SHA, to find where sqlite3.c's plain -c count moves.
cd /home/user/buster/build/wt-head || exit 1
mkdir -p /home/user/buster/build/g2-4252/bin5
n=0
for c in 89f90651d 2abda1111 3bfb25959 f74e46ed2 58e116a84 d60e3fedd b192a8b3f 451476ebb; do
    n=$((n+1))
    git checkout -q --detach $c || { echo "checkout $c failed"; continue; }
    if BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0 BUSTER_PGO_TRAIN='' BUSTER_PGO_CORPUS='' \
       BUSTER_CLANG_TIMING=off BUSTER_PARALLEL_CODEGEN=auto BUSTER_RELEASE_PARTS=0 ./build.sh --config Release --jobs 3 > /home/user/buster/build/g2-4252/bin5/$n-$c.log 2>&1; then
        cp --reflink=never build/compiler /home/user/buster/build/g2-4252/bin5/v$n-$c
        echo "built $n $c"
    else
        echo "FAILED $n $c"
    fi
done
git checkout -q --detach 0e8e27d2a
echo done
