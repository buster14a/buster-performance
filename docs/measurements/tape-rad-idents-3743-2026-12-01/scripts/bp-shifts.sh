#!/usr/bin/env bash
# Eight placements of one tree's tape unit. Usage: bp-shifts.sh TREE   (takes the lock itself, once)
set -euo pipefail
tree=$1
cd ~/buster-fast-bench/3743-claude-rad/$tree
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
mkdir -p ../shifts-$tree
~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh shifts --config Release "$PWD/../shifts-$tree" c_tape.c 0 528 1056 1584 2112 2640 3168 3696 > ../shifts-$tree.log 2>&1
echo "exit $?" >> ../shifts-$tree.log
