#!/bin/bash
# regress.sh COMMIT: CI's three shards of the build's regressions, each in a checkout of its own
S=/tmp/claude-0/s/807251852245/scratchpad; export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH
one() { W=$S/regr$1; git -C $S/cand worktree remove --force $W 2>/dev/null; rm -rf $W; git -C $S/cand worktree add -q --detach $W $2 && cd $W && cc -std=c17 -O2 -Wall -Wextra -Werror -o build-regression src/buster/tools/ci/build_regression.c && ./build-regression --shard $1/3 > $S/dbg/regr$1.log 2>&1; local status=$?; echo "$(date -u +%T) regressions $1/3: exit $status, $(grep -c 'ok:' $S/dbg/regr$1.log) checks; $(grep FAILED $S/dbg/regr$1.log | cut -c1-200)"; cd $S && git -C $S/cand worktree remove --force $W; }
for k in 1 2 3; do one $k $1; done
