#!/bin/bash
# commits.sh [RECEIPT]: the real commits, from the trees that redo.sh has made on mod2-soon. With RECEIPT the last one gets the three lines of what was measured
set -e
S=/tmp/claude-0/s/807251852245/scratchpad; W=$S/cand; M=/home/user/wt-mod2; BR=claude/funny-shannon-q2h8ev
base=$(git -C $M rev-parse 'mod2-soon^{commit}'); trees=($(git -C $M rev-parse 'mod2-tool^{tree}' 'mod2-moved^{tree}' 'wip/mod2^{tree}'))
[ -d $W ] || git -C $M worktree add -q --detach $W $base
cd $W; git checkout -q -f --detach $base; git clean -fdq
sh .githooks/enable-sign-off.sh --maintainer-session > $S/dbg/signoff.log 2>&1 || { cat $S/dbg/signoff.log; exit 1; }
for i in 1 2 3; do
  git read-tree -u --reset ${trees[$((i - 1))]}
  cp $S/mod2/msg/$i $S/dbg/msg
  [ $i = 3 ] && [ -n "$1" ] && printf 'Measured-Base: %s\nMeasured-Tree: %s\nMeasured-Receipt: %s\n' $base ${trees[2]} "$1" >> $S/dbg/msg
  git commit -q -F $S/dbg/msg
  [ "$(git rev-parse 'HEAD^{tree}')" = ${trees[$((i - 1))]} ] || { echo "commit $i has another tree"; exit 1; }
done
git branch -f mod2-candidate HEAD
git log --format='%h %an | %s | %(trailers:key=Signed-off-by,valueonly,separator=%x2C)' $base..HEAD | cat; git log -1 --format=%B | tail -8
