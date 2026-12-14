#!/bin/bash
# Step 0's gate itself (tools/ci/correctness.tests' two rows, with --list), a lock hold each, from main's tree: each
# file's verdict (differs, writes, leaves) and the run's counts.
set -uo pipefail
. "$(dirname "$0")/common.sh"
mkdir -p $W/results/gate
cd $W/main
$LOCK timeout -k 15 540 $MAIN test-tape --differential --jobs $JOBS --tape-ceiling 0 --tape-floor 513 --list $W/results/gate/tests.list tests -- $PINNED > $W/results/gate/tests.log 2>&1
echo "tests exit $?" >> $W/results/gate/tests.log
$LOCK timeout -k 15 540 $MAIN test-tape --differential --jobs $JOBS --tape-ceiling 0 --tape-floor 198 --list $W/results/gate/cts.list build/c-testsuite/tests/single-exec -- $PINNED > $W/results/gate/cts.log 2>&1
echo "cts exit $?" >> $W/results/gate/cts.log
echo gate-done
