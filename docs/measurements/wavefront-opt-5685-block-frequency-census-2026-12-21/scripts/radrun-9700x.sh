#!/bin/bash
# buster#5685: dump raddbg.wfir with the stock B1 harness (61e50622, the B2 record base), the B1 record's RAD flags.
set -euo pipefail
W=$HOME/buster-fast-bench/5685-claude
cd $W
./bin/wf_opt_b1_test --file raddebugger/src/raddbg/raddbg_main.c --dump-bin raddbg.wfir --unity-lazy -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES \
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
    -Iraddebugger/src -Iraddebugger/build -I/usr/include/freetype2 > rad.log 2>&1
echo "exit $?" >> rad.log
