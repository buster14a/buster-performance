#!/usr/bin/env bash
# gates.sh: test-tape --cross-check on ident3, and CI's two differentials on main2 and ident3, their verdicts compared.
# Each run holds the lock on its own.
set -uo pipefail
cd ~/buster-fast-bench/tape-claude-ky3spc
export EXCLUSIVE_OWNER=claude-tape-ky3spc EXCLUSIVE_TITLE="tape path compile speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
W=$PWD
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
   -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include)
if [ ! -f c-testsuite/tests/single-exec/00001.c ]; then
  rm -rf c-testsuite && git init -q --template= c-testsuite && git -C c-testsuite fetch -q --depth 1 https://github.com/c-testsuite/c-testsuite 5c7275656d751de0e68b2d340a95b5681858ed07 && git -C c-testsuite checkout -q FETCH_HEAD
fi
{
(cd ident3 && ~/buster-fast-bench/exclusive.sh ./build/compiler test-tape --cross-check > ../gate-test-tape.log 2>&1; echo "test-tape exit $?")
for t in main2 ident3; do
  (cd $t && ~/buster-fast-bench/exclusive.sh ./build/compiler test-tape --differential --jobs 8 --tape-ceiling 46 --tape-floor 509 --list ../verdicts-tests-$t.txt tests -- "${H[@]}" > ../gate-diff-tests-$t.log 2>&1; echo "differential tests/ $t exit $?")
  (cd $t && ~/buster-fast-bench/exclusive.sh ./build/compiler test-tape --differential --jobs 8 --tape-ceiling 0 --tape-floor 198 --list ../verdicts-cts-$t.txt $W/c-testsuite/tests/single-exec -- "${H[@]}" > ../gate-diff-cts-$t.log 2>&1; echo "differential c-testsuite $t exit $?")
done
cmp verdicts-tests-main2.txt verdicts-tests-ident3.txt && echo "tests/ verdicts the same"
cmp verdicts-cts-main2.txt verdicts-cts-ident3.txt && echo "c-testsuite verdicts the same"
tail -3 gate-test-tape.log gate-diff-*.log
echo done
} > gates.log 2>&1
