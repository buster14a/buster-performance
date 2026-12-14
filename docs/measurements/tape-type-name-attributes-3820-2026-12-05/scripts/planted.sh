#!/bin/bash
# planted.sh: the fix with the switch's default unmarked, built (stopping if the build fails) and tested by test-tape;
# then the fix restored and rebuilt. The lock is taken per step.
set -uo pipefail
. "$(dirname "$0")/common.sh"
cd $W
git -C work checkout -q -- src/buster/compiler/c_tape_types.c
git -C work apply $W/fix.patch --include=src/buster/compiler/c_tape_types.c
sed -i 's|default: attributes->flags \|= BUSTER_TAPE_ATTR_DECLARATION; break;|default: break;|' work/src/buster/compiler/c_tape_types.c
echo "marks left: $(grep -c 'default: attributes->flags |= BUSTER_TAPE_ATTR_DECLARATION' work/src/buster/compiler/c_tape_types.c)"
rm -f work/build/compiler
(cd work && $LOCK timeout -k 15 900 ./build.sh --config Release) > results/build-planted.log 2>&1
status=$?
echo "planted build exit $status"; tail -1 results/build-planted.log
if [ $status -eq 0 ] && [ -x work/build/compiler ]; then
    ./testtape.sh work test-tape-planted.log
    grep -c "answered" results/test-tape-planted.log
fi
git -C work checkout -q -- src/buster/compiler/c_tape_types.c
git -C work apply $W/fix.patch --include=src/buster/compiler/c_tape_types.c
echo "marks restored: $(grep -c 'default: attributes->flags |= BUSTER_TAPE_ATTR_DECLARATION' work/src/buster/compiler/c_tape_types.c)"
(cd work && $LOCK timeout -k 15 900 ./build.sh --config Release) > results/build-restored.log 2>&1; echo "restored build exit $?"; tail -1 results/build-restored.log
echo "== planted done"
