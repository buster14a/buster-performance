#!/usr/bin/env bash
# Trees for #1213's acceptance: base (2b8c2209e, main before #3541), cand (e347ec526, #3541's merge), main (33996a14).
set -u
D=$HOME/buster-fast-bench/1213-claude
mkdir -p $D/bin $D/results
cd $D
if [ ! -d base ]; then git clone -q --reference-if-able $HOME/buster-fast-bench/3070-claude/base --dissociate https://github.com/buster14a/buster base; fi
git -C base fetch -q origin main
git -C base checkout -q --detach 2b8c2209e9889cd8d529730936dd94bdb7396187
for t in cand main; do
    if [ ! -d $t ]; then git clone -q base $t; fi
    git -C $t fetch -q ../base refs/remotes/origin/main
done
git -C cand checkout -q --detach e347ec526
git -C main checkout -q --detach 33996a14
for t in base cand main; do echo "$t $(git -C $t log -1 --format='%H %s')"; done
