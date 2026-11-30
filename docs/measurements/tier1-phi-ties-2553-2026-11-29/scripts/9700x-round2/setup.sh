#!/usr/bin/env bash
# 2553 (tied phi operands, final head) runtime, step 0: the workspace. Inputs copied from the first round's
# (2553-claude-ties, checked by their SHA-256 below); clean clones of buster: base is main at 8941d4a2, head the pull
# request's head (buster#3761, branch claude/magical-meitner-9a9s1t) at 1e06441044b842e234bcdb1706634076be16925b.
set -eu
W=$HOME/buster-fast-bench/2553-claude-ties2
BASE=8941d4a2b41281a78585ab87634c790842daf23b
HEAD=1e06441044b842e234bcdb1706634076be16925b
mkdir -p $W && cd $W
[ -d inputs ] || cp -a $HOME/buster-fast-bench/2553-claude-ties/inputs inputs
(cd inputs && sha256sum sqlite/sqlite3.c st/speedtest1.c st/speedtest1-unity.c lua/*.lua ref/*.out lua/lua-5.4.8/src/lvm.c) > inputs.sha256
for t in base head; do
    rm -rf $t
    git clone -q https://github.com/buster14a/buster.git $t
done
git -C base checkout -q $BASE
git -C head fetch -q origin claude/magical-meitner-9a9s1t
git -C head checkout -q $HEAD
echo "base $(git -C base rev-parse HEAD) head $(git -C head rev-parse HEAD)" > revisions.txt
