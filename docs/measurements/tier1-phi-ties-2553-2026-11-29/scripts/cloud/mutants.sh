#!/usr/bin/env bash
# mutants.sh: each of the branch's two rules reverted in turn; test-tier1-emit must fail its fixture each time.
S=/tmp/claude-0/-home-user/df9fcf9e-b1ce-56aa-9817-5ce73d395774/scratchpad
cd /home/user/buster
for m in returned tie; do
    p=$S/returned.patch; [ $m = tie ] && p=$S/bp/head.patch
    git apply -R $p || { echo "$m: revert failed"; continue; }
    BUSTER_DEBUG_INFO=0 ./build.sh --config Release > $S/mutant-$m-build.log 2>&1
    echo "== mutant $m (build $?)"
    ./build/compiler test-tier1-emit 2>&1 | grep -E "joined|failures" | grep -v " 0 failures" | head -6
    git apply $p
done
git status --short
echo mutants-done
