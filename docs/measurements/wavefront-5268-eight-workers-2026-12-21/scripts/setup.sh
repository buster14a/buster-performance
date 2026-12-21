#!/bin/bash
# setup.sh: builds the measured drivers and the runner, each in one hold of the lock, with the 9700X job's clang.
set -u
cd "$(dirname "$0")"
clang="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
mkdir -p bin results
status=0
run() { timeout -k 5 900 ./lock.sh timeout -k 5 300 "$@"; }
run "$clang" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Ibuster/src buster/tools/wavefront/wf_cc.c -o bin/buster-wf-cc > build-wf-cc.log 2>&1 || status=1
run "$clang" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Ibuster/src buster/tools/wavefront/wf_driver.c -o bin/buster-wf -lm > build-wf.log 2>&1 || status=1
run "$clang" -std=c17 -O2 -Wall -Wextra -Werror tools/allcore.c -o bin/allcore -lm > build-allcore.log 2>&1 || status=1
run "$clang" -O2 -static -Wall -Wextra -Werror tools/thpoff.c -o bin/thpoff > build-thpoff.log 2>&1 || status=1
"$clang" --version | head -1 > toolchain.txt
sha256sum bin/* tools/* ./*.sh > SHA256SUMS.host 2>&1
echo "setup exit $status" > setup.done
exit $status
