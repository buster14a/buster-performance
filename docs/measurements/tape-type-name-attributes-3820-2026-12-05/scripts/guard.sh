#!/bin/bash
# guard.sh: once verify.sh reaches its (broken) restore build, stop it, restore the fix in work and rebuild it.
set -uo pipefail
. "$(dirname "$0")/common.sh"
cd $W
while [ ! -e results/build-restored.log ]; do sleep 5; done
for p in $(pgrep -f exclusive.sh); do
    [ "$(readlink /proc/$p/cwd)" = "$W/work" ] && kill $p
done
pkill -f '[.]/verify.sh'
sleep 2
git -C work checkout -q -- src/buster/compiler/c_tape_types.c
git -C work apply $W/fix.patch --include=src/buster/compiler/c_tape_types.c
git -C work diff --stat
grep -c 'default: attributes->flags |= BUSTER_TAPE_ATTR_DECLARATION; break;' work/src/buster/compiler/c_tape_types.c
(cd work && $LOCK timeout -k 15 900 ./build.sh --config Release) > results/build-restored.log 2>&1; echo "restored build exit $?"; tail -1 results/build-restored.log
echo "== guard done"
