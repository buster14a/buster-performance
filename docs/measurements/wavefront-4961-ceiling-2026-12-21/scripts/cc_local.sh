#!/bin/bash
# Container build of the driver with the batch lowerer: cc_local.sh OUT [-O1|-O3] [extra flags]
cd /home/user/buster || exit 1
out=$1; opt=${2:--O1}; shift 2
timeout 600 clang "$opt" -g -march=znver4 -mno-sse4a -fno-strict-aliasing -Wall -Wextra -Wno-initializer-overrides -ferror-limit=80 -Isrc "$@" tools/wavefront/wf_driver.c -o "build/ceiling/bin/$out" -lm
