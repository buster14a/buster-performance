#!/usr/bin/env bash
# Worktrees main2 (origin/main) and ident3 (origin/main and ident3.patch), each built for Release (znver5), then each
# linked at eight placements of c_tape.c's code. Each build holds the lock on its own.
set -uo pipefail
cd ~/buster-fast-bench/tape-claude-ky3spc
export EXCLUSIVE_OWNER=claude-tape-ky3spc EXCLUSIVE_TITLE="tape path compile speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
base=$1
git -C repo fetch -q origin main
for t in main2 ident3; do
  [ -d $t ] || git -C repo worktree add --detach ../$t $base > /dev/null 2>&1
done
(cd ident3 && git apply ../ident3.patch) || { echo "apply failed"; exit 1; }
for t in main2 ident3; do
  (cd $t && ~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 ./build.sh --config Release > ../build-$t.log 2>&1; echo "build $t exit $?")
  (cd $t && ~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 ./build.sh shifts --config Release ../shifts-$t c_tape.c 0 528 1056 1584 2112 2640 3168 3696 > ../shifts-$t.log 2>&1; echo "shifts $t exit $?")
done
echo done
