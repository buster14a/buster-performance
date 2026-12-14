#!/bin/bash
# verify.sh: base against the fix (the tree `work`): objects, counts, the parameters' cases, the call graph, and a fault
# planted in the fix (the switch's default without the mark) under test-tape. The lock is taken per step.
set -uo pipefail
. "$(dirname "$0")/common.sh"
cd $W
echo "== compare"; $LOCK timeout -k 10 600 ./compare.sh base work
echo "== count"; $LOCK timeout -k 10 600 ./count.sh base work 5 > results/count.txt; tail -3 results/count.txt
echo "== params base"; $LOCK timeout -k 10 120 ./params.sh base
echo "== params work"; $LOCK timeout -k 10 120 ./params.sh work
echo "== call graph"; (cd work && $LOCK timeout -k 15 900 ./build.sh check-call-graph --config Release) > results/call-graph.log 2>&1; echo "exit $?"; tail -3 results/call-graph.log
echo "== planted"
sed -i 's|default: attributes->flags \|= BUSTER_TAPE_ATTR_DECLARATION; break;|default: break;|' work/src/buster/compiler/c_tape_types.c
git -C work diff --stat
(cd work && $LOCK timeout -k 15 900 ./build.sh --config Release) > results/build-planted.log 2>&1; tail -1 results/build-planted.log
./testtape.sh work test-tape-planted.log; grep "^test-tape: " results/test-tape-planted.log | grep -c "answered"
git -C work checkout -q -- src/buster/compiler/c_tape_types.c && git -C work apply fix.patch --include=src/buster/compiler/c_tape_types.c 2>/dev/null
git -C work diff --stat
(cd work && $LOCK timeout -k 15 900 ./build.sh --config Release) > results/build-restored.log 2>&1; tail -1 results/build-restored.log
echo "== verify done"
