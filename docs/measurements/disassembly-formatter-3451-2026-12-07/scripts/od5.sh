#!/bin/bash
# od.sh: the change as it is to be merged, built Release, then its tests with the GNU oracle, each under the lock.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3451 EXCLUSIVE_TITLE='disassembly formatter' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3451
./mkd.sh d6 75a8ad93544e94f9e6d452107be17cd2bed01ca0 dis-final5.patch
[ -f compiler-d6 ] || { echo build > od5.done; exit 1; }
cd tree-d6
for t in "test-x86-disassembler --objdump" "test-x86-intrinsics" "test-assembly-output" "benchmark-x86-disassembler"; do
    n=$(echo "$t" | tr ' ' '_')
    ~/buster-fast-bench/exclusive.sh taskset -c 2 ./build/compiler $t > ../od5-$n.log 2>&1; echo "$t: $?" >> ../od5.status
done
echo done > ../od5.done
