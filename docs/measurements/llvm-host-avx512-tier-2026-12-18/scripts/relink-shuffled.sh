#!/bin/bash
# relink-shuffled.sh BUILD OUT SEED: relink BUILD's clang-23 and lld from the same objects
# with lld --shuffle-sections on .text*, giving a same-ISA layout control (arm v4s).
set -eu
B=$1; OUT=$2; SEED=$3
mkdir -p $OUT
cd $B
for t in clang-23 lld; do
    cmd=$(ninja -t commands bin/$t | tail -1)
    cmd=${cmd#: && }                 # ninja wraps links as ": && LINK && <post steps>"
    cmd=${cmd%% && *}                # keep the link alone
    cmd=${cmd/-o bin\/$t /-Wl,--shuffle-sections='.text*=$SEED' -o $OUT\/$t }
    eval "$cmd"
done
