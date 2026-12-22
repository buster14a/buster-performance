#!/bin/bash
# prep.sh BASE HEAD: base and head trees built Release under the lock (one hold each), and the inputs compiled in a third.
set -u
D=$HOME/buster-fast-bench/5845-claude; cd $D || exit 2
export EXCLUSIVE_OWNER=claude-5845 EXCLUSIVE_TITLE="Linker: --merge-strings note (#5845)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5845
mkdir -p trees bin inputs logs results lists
for t in "base $1" "head $2"; do
    set -- $t
    [ -d trees/$1 ] || git clone -q --no-checkout --depth 1 https://github.com/buster14a/buster trees/$1
    (cd trees/$1 && git fetch -q --depth 1 origin $2 && git checkout -q --detach $2 && git rev-parse HEAD) || exit 1
    (cd trees/$1 && ~/buster-fast-bench/exclusive.sh timeout -k 15 600 ./build.sh --config Release) > logs/build-$1.log 2>&1
    echo "build $1 exit $?"
    for c in a b; do cp trees/$1/build/buster-ld bin/$1-$c; done
done
clang -O2 -o bin/linkbench scripts/linkbench.c
~/buster-fast-bench/exclusive.sh timeout -k 5 200 scripts/inputs.sh > logs/inputs.log 2>&1; echo "inputs exit $?"
sha256sum bin/* ; echo finished
