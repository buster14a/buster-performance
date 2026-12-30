#!/bin/bash
# main-asan.sh REV: test-lanes of REV with ASan on the 9700X
D=/home/david/buster-fast-bench/claude-6269-gates; W=$D/srcmain; [ -d $W ] || git clone -q $D/src4b $W; cd $W && git fetch -q origin $1 2>/dev/null; git checkout -q --detach $1 || exit 1
export PATH=$D/tools/bin:$PATH CLANG=$D/tools/bin/clang BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=vector BUSTER_SANITIZER=address BUSTER_SANITIZER_OPTIMIZATION=3
./build.sh --config Release > $D/log4b/main-asan-build.log 2>&1; echo "build: exit $?"; for i in 1 2 3; do $(./build.sh print-output --config Release) test-lanes 2>&1 | grep "doesn't hold\|tests failed\|tests, "; done; stat -f -c '%T' $W /tmp /dev/shm
