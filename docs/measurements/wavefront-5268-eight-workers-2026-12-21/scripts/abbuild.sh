#!/bin/bash
# abbuild.sh: builds bin/buster-wf-ab, the bench driver from a copy of the source in which wf_unmap_source marks the
# range it maps anonymous again MADV_NOHUGEPAGE when BUSTER_WF_AB_NOHUGE is in the environment (ab.patch.py). One
# executable serves both arms, so code placement is the same in both. Run inside one hold of the lock.
set -u
cd "$(dirname "$0")"
clang="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
rm -rf buster-ab && mkdir buster-ab && cp -r buster/src buster/tools buster-ab/ || exit 1
python3 ab.patch.py buster-ab/src/buster/compiler/c_wavefront.c || exit 1
diff -u buster/src/buster/compiler/c_wavefront.c buster-ab/src/buster/compiler/c_wavefront.c > ab.diff
"$clang" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Ibuster-ab/src buster-ab/tools/wavefront/wf_driver.c -o bin/buster-wf-ab -lm > build-wf-ab.log 2>&1
status=$?
sha256sum bin/buster-wf-ab > SHA256SUMS.ab
echo "abbuild exit $status" > abbuild.done
exit $status
