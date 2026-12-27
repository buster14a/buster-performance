#!/bin/bash
# proofs.sh: the renamed parent, and all comparisons that need no 9700X, for mod2-soon and wip/mod2
S=/tmp/claude-0/s/807251852245/scratchpad; export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH
bash $S/mod2/names.sh mod2-soon $S/mod2/names.patch | cut -c1-24
cd $S && rm -rf renamedwt && git -C /home/user/wt-mod2 worktree prune && git -C /home/user/wt-mod2 worktree add -q --detach $S/renamedwt mod2-soon && cd $S/renamedwt && git apply $S/mod2/names.patch && git -c core.hooksPath=/dev/null commit -qam "WIP: the renamed parent" && git tag -f mod2-renamed HEAD > /dev/null
cd /home/user/wt-mod2 && git worktree remove --force $S/renamedwt; rm -rf build/same build/same-strict $S/e2e/record; mkdir -p $S/e2e/record; cp $S/mod2/names.patch $S/e2e/record/
for p in "same-code src/buster/tools/ci/same-code.c" "bench src/buster/tools/dev/bench.c -lm" "receipt src/buster/tools/ci/receipt.c"; do set -- $p; clang -std=gnu17 -O2 -w -Isrc $2 -o build/$1 $3 || echo "$1 failed"; done
build/receipt --self-test | tail -1 | cut -c1-60; build/bench --self-test > $S/mod2/bench.log 2>&1; echo "bench self-test: exit $?"
D=/home/user/buster-performance/docs/measurements/move-dry-run-6269-2026-12-25/scripts; bash $D/code.sh; bash $D/rest.sh; bash $D/linked.sh
build/receipt make $S/e2e/record mod2-soon mod2-renamed names.patch wip/mod2 | tail -1
build/receipt check $S/e2e/record --base-commit $(git rev-parse mod2-soon) --base-tree $(git rev-parse 'mod2-soon^{tree}') --tree $(git rev-parse 'wip/mod2^{tree}') --root . 2>&1 | grep -v 'speed buster-\|times [a-z]* is missing\|never run for\|doesn.t start\|only made in\|own run audits' 
