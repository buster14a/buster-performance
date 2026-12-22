#!/bin/bash
# prep.sh: builds the three buster trees (Release, native, benchpress's staged toolchain), one hold each, then the RAD unit.
set -u
D=$HOME/buster-fast-bench/5842-claude
export EXCLUSIVE_OWNER=claude-5842 EXCLUSIVE_TITLE="Linker: rerun #4273's 10-input matrix on current main (#5842)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5842
echo $$ > $D/prep.pid
cd $D
for t in "main c03ccb09c84aceaa3ea5f724cae41b9f562ce1c4" "p4871 87f541638229924090e4333f8e84bda75b28f62f" "self fe606dc70c9dcefaac26b3fd87522a5acd6368c0"; do
    set -- $t
    if [ ! -d trees/$1 ]; then git clone -q --no-checkout --depth 1 https://github.com/buster14a/buster trees/$1; fi
    (cd trees/$1 && git fetch -q --depth 1 origin $2 && git checkout -q --detach $2 && git rev-parse HEAD) > logs/checkout-$1.log 2>&1 || { echo "checkout $1 failed"; exit 1; }
done
R=$D/inputs/raddebugger
[ -d $R/.git ] || git init -q $R
(cd $R && git fetch -q --depth 1 https://github.com/EpicGamesExt/raddebugger 5b0d5f67a46af5fffa52322e95a116dabf393103 && git checkout -q --detach FETCH_HEAD && git rev-parse HEAD) > logs/checkout-rad.log 2>&1
for t in main p4871 self; do
    (cd trees/$t && ~/buster-fast-bench/exclusive.sh timeout -k 15 1200 ./build.sh --config Release) > logs/build-$t.log 2>&1
    echo "build $t exit $?"
done
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./scripts/prep-rad.sh > logs/prep-rad.log 2>&1
echo "prep-rad exit $?"
echo finished
