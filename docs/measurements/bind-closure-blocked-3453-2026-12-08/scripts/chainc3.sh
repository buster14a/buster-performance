#!/bin/bash
# ch3 (the names a byte each, the filter folded from their rows) against cb0 and ch2; gate gc3, three rounds. ch1 (16
# compared names in front of the filter) lost every row of gc2 and goes.
cd ~/buster-fast-bench/3453-claude-epic
rm -f chainc3.status
git -C base worktree remove --force "$PWD/tree-ch1" 2>/dev/null; rm -rf shifts-ch1; rm -f compiler-ch1 compiler-ch1s*
M=f974b156d09b37a6280529cd88b1baa068a00f3f
./mkb.sh ch3 $M ch3.patch
if [ "$(cat mkb-ch3.status)" = ok ]; then
    ./gatec.sh gc3 3 cb0 ch2 ch3 > gatec-gc3.log 2>&1
fi
echo done > chainc3.status
