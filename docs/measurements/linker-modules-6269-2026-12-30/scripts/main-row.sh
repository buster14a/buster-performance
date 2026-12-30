#!/bin/bash
# main-row.sh REV: Release of REV and correctness.tests, on the 9700X
D=/home/david/buster-fast-bench/claude-6269-gates; cd $D/srcmain && git checkout -q --detach $1 || exit 1
export PATH=$D/tools/bin:$PATH CLANG=$D/tools/bin/clang BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=vector
./build.sh --config Release > $D/log4b/main-build.log 2>&1; echo "build: exit $?"; $(./build.sh print-output --config Release) parallel --jobs 8 --timeout 100 < src/buster/tools/ci/correctness.tests > $D/log4b/main-Release.log 2>&1; echo "tests: exit $? $(grep '^parallel: .* passed' $D/log4b/main-Release.log)"
