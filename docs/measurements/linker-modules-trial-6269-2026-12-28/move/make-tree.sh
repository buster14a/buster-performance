#!/bin/bash
# make-tree.sh: the trial tree from its commit: the list, the move, and the changes by hand (hand.py)
set -e
S=/trial/mod4; export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH
cd $S/tree && git reset -q --hard && git clean -fdq src
cd /home/user/wt-mod3c
python3 -I $S/names2.py $S/tree $S/all.names > $S/names.out
build/restructure --names $S/all.names apply --staged $S/tree > $S/apply.out 2>&1 || { grep -v "^dropped" $S/apply.out; exit 1; }
cd $S/tree && python3 -I $S/hand.py
