#!/bin/sh
cd ~/buster-fast-bench/4271-claude/buster || exit 1
export EXCLUSIVE_OWNER=claude-4271 EXCLUSIVE_TITLE="Zen 5 rows for vcvtts*2usi r32" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4271
BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > ../build.log 2>&1
echo "build exit $?" > ../status
~/buster-fast-bench/exclusive.sh taskset -c 2 ./build/compiler measure-x86-zen5 --missing --table > ../rows.txt 2> ../measure.err
echo "measure exit $?" >> ../status
