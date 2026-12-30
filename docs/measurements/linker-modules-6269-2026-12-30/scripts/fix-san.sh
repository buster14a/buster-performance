#!/bin/bash
# fix-san.sh: test-lanes and the base's modules alone, on src4c with ASan, TSan and MSan
D=/home/david/buster-fast-bench/claude-6269-gates; cd $D/src4c || exit 1; export PATH=$D/tools/bin:$PATH CLANG=$D/tools/bin/clang BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=vector BUSTER_SANITIZER_OPTIMIZATION=3
for s in address thread memory; do export BUSTER_SANITIZER=$s; ./build.sh --config Release > $D/log4b/fix-$s-build.log 2>&1; echo "$s build: exit $?"; for i in 1 2 3; do $(./build.sh print-output --config Release) test-lanes 2>&1 | grep "doesn't hold\|tests, "; done; done
