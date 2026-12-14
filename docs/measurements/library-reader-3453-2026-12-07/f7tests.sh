#!/bin/bash
# f7tests.sh: the final form's tests on the 9700X's own libraries and runtime (tree-f7: 21d11ac55 with f7.patch), a
# hold each, then benchmark-import with the larger libraries on CPU 2.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='library import fallback' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
L=~/buster-fast-bench/exclusive.sh
mkdir -p lr-f7; rm -f lr-f7/tests.txt lr-f7/tests.done
cd tree-f7 || exit 1
for t in "test-import --cross-check" "test-link" "test-bind --cross-check" "test-dynamic --cross-check" "test-static --cross-check" "test-foreign --cross-check" "test-snapshot"; do
    log=../lr-f7/$(echo "$t" | tr ' ' '_').log
    $L timeout -k 5 100 ./build/compiler $t > $log 2>&1
    echo "$t: $? $(tail -1 $log)" >> ../lr-f7/tests.txt
done
$L timeout -k 5 100 taskset -c 2 ./build/compiler benchmark-import --library /usr/lib/libstdc++.so.6 --library /usr/lib/libLLVM.so.23.1 --archive /usr/lib/libc.a > ../lr-f7/benchmark-import.log 2>&1
echo "benchmark-import: $?" >> ../lr-f7/tests.txt
echo done > ../lr-f7/tests.done
