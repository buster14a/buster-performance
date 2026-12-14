#!/bin/bash
# head.sh: the change's tree (tree-ah, compiler-ah) built Release, then the linker's tests in it, a hold of the lock
# each, then six rounds of the gate with it. Writes head.status.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='whole-archive reader' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
rm -rf tree-ah mk-ah.status arch/tests-ah.status arch/head.status
./mk4.sh ah f384341daddea27f2f248d922ac77faa8494eadf arch/arch-head.patch
if [ "$(cat mk-ah.status)" = ok ]; then
    cd tree-ah
    i=0
    for t in "test-import --cross-check" "test-foreign --cross-check" "test-link" "test-bind --cross-check" "test-dynamic --cross-check" "test-static --cross-check" "test-foreign-corpus"; do
        i=$((i + 1))
        ~/buster-fast-bench/exclusive.sh timeout -k 5 420 ./build/compiler $t > ../arch/tests-ah-$i.log 2>&1
        echo "$t: $?" >> ../arch/tests-ah.status
    done
    cd ../arch
    ./gate.sh gh 1 6 "" lists ah
fi
echo done > ~/buster-fast-bench/3453-index-claude-fable/arch/head.status
