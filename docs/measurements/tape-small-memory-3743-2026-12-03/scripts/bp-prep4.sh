#!/usr/bin/env bash
# ident4 (origin/main and ident4.patch): built for Release (znver5) and linked at eight placements.
set -uo pipefail
cd ~/buster-fast-bench/tape-claude-ky3spc
export EXCLUSIVE_OWNER=claude-tape-ky3spc EXCLUSIVE_TITLE="tape path compile speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
[ -d ident4 ] || git -C repo worktree add --detach ../ident4 $1 > /dev/null 2>&1
(cd ident4 && git checkout -q -- . && git apply ../ident4.patch) || { echo "apply failed"; exit 1; }
(cd ident4 && ~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 ./build.sh --config Release > ../build-ident4.log 2>&1; echo "build ident4 exit $?")
(cd ident4 && ~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 ./build.sh shifts --config Release ../shifts-ident4 c_tape.c 0 528 1056 1584 2112 2640 3168 3696 > ../shifts-ident4.log 2>&1; echo "shifts ident4 exit $?")
echo done
