#!/bin/bash
# final.sh: the first minutes of the final round, on the newest main: the move, the real commits, the quick checks, which hot functions move, and the
# comparisons for the 9700X. all2.sh and proofs.sh follow on the same pair
S=/tmp/claude-0/s/807251852245/scratchpad; export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH; say() { echo "$(date -u +%T) $*"; }
cd /home/user/wt-mod2 && git fetch -q origin main && B=$(git rev-parse "${1:-origin/main}") && echo $B > $S/mod2/next.txt && git checkout -q -f --detach $B && git clean -fdq docs src tests tools cmake .github .agents .clangd .gitattributes && git tag -f mod2-soon HEAD > /dev/null
bash $S/mod2/redo.sh mod2-soon > $S/mod2/redo.log 2>&1; say "move: exit $?, $(tail -1 $S/apply.log); kept samples: $(grep -c '^kept' $S/apply.log)"; git add -A && git -c core.hooksPath=/dev/null commit -q -m "WIP: by hand"
bash $S/mod2/commits.sh | head -3 | cut -c1-80; say "base $B, tree $(git rev-parse 'wip/mod2^{tree}'), candidate $(git -C $S/cand rev-parse HEAD)"
(bash $S/mod2/policy.sh $S/cand | grep -v '  ok') &
(bash $S/mod2/nine.sh build sweep times) & wait
clang -std=gnu17 -O2 -w -Isrc src/buster/tools/ci/same-code.c -o build/same-code; rm -rf $S/dbg/hot1; build/same-code revisions $S/dbg/hot1 mod2-soon wip/mod2 > $S/dbg/hot1.report 2>&1; grep 'evidence result hot' $S/dbg/hot1.report | awk '{print $4,$6}' | sort | uniq -c; say "ready: send with nine.sh send, linker too if buster-ld moves"
