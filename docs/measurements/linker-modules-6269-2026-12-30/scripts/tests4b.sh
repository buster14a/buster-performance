#!/bin/bash
# tests4b.sh LEVEL: a clean Develop build of 4b at that level, and all of correctness.tests on it, in one hold
D=/home/david/buster-fast-bench/claude-6269-gates; l=$1; W=$D/dev-$l; export PATH=$D/tools/bin:$PATH BUSTER_TOOLCHAIN=path CLANG=$D/tools/bin/clang BUSTER_HOST_ARCH=vector
if [ ! -d $W ]; then git clone -q $D/src4b $W && sed -i "s/^set(BUSTER_DEVELOP_CONFIGURATION_OPTIMIZATION -O1)/set(BUSTER_DEVELOP_CONFIGURATION_OPTIMIZATION -$l)/" $W/cmake/BusterSettings.cmake; fi
cd $W || exit 1; grep -h "^set(BUSTER_DEVELOP_CONFIGURATION_OPTIMIZATION" cmake/BusterSettings.cmake
b=$(date +%s%N); ./build.sh > $D/build-$l.log 2>&1; echo "$l build: exit $?, $(( ($(date +%s%N) - b) / 1000000 )) ms"
c=$(./build.sh print-output); timeout 110 $c parallel --jobs 8 --timeout 100 < src/buster/tools/ci/correctness.tests > $D/tests-$l.log 2>&1; echo "$l tests: exit $? $(grep "^parallel: 19 commands in" $D/tests-$l.log | tail -1)"
grep -E "^== .*: (failed|timed out|stopped)" $D/tests-$l.log | cut -c1-160
