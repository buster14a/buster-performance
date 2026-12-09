#!/bin/bash
# variants21.sh: zen5 Release builds of #4585's G2 fix, one commit at a time, in wt-trial4645.
W=/home/user/buster/build/wt-trial4645
OUT=/home/user/buster/build/selfhost-4252/bin21
for pair in "vS d1f2f7cba" "vSH d5f178a5f" "vSHC 61be53a21"; do
    set -- $pair
    git -C $W checkout -q --detach $2 || exit 1
    /home/user/buster/build/selfhost-4252/zen5-build.sh $W > $OUT/$1-build.log 2>&1 || { echo "$1 build failed"; tail -30 $OUT/$1-build.log; exit 1; }
    cp --reflink=never $W/build/compiler $OUT/$1
    echo "$1 $(sha256sum < $OUT/$1 | cut -c1-64)"
done
