#!/bin/bash
# variants9.sh: the commits between 89f90651d and 2abda1111, p1+p3 on 0e8e27d2a, the committed head 95d0cb1a3 and two
# shapes of its sym_kinds record, built in build/wt-head as znver5 Release compilers into build/g2-4252/bin9/.
cd /home/user/buster/build/wt-head || exit 1
build() {
    if BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0 BUSTER_PGO_TRAIN='' BUSTER_PGO_CORPUS='' \
       BUSTER_CLANG_TIMING=off BUSTER_PARALLEL_CODEGEN=auto BUSTER_RELEASE_PARTS=0 ./build.sh --config Release --jobs 3 > /home/user/buster/build/g2-4252/bin9/$1.log 2>&1; then
        cp --reflink=never build/compiler /home/user/buster/build/g2-4252/bin9/$1
        echo "built $1 $(grep -o '[0-9]* units compiled' /home/user/buster/build/g2-4252/bin9/$1.log)"
    else
        echo "FAILED $1"
    fi
}
n=0
for c in 7f4ff7306 c73c96cf5 3f8646732 105b3e7cf; do
    n=$((n+1)); git checkout -q -- src; git checkout -q --detach $c || { echo "checkout $c failed"; continue; }
    build c$n-$c
done
git checkout -q -- src; git checkout -q --detach 0e8e27d2a && python3 /home/user/buster/build/g2-4252/p13.py . && build p13
git checkout -q -- src; git checkout -q --detach 95d0cb1a3 && build h2
for v in e1 e2; do
    git checkout -q -- src; python3 /home/user/buster/build/g2-4252/e12.py . $v && git diff > /home/user/buster/build/g2-4252/bin9/$v.diff && build $v
done
git checkout -q -- src
echo done
