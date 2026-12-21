#!/bin/bash
# Regenerate the variant sources: base is the tree's main inflate.c, then thresholds and pre-#5729.
set -u
D=$HOME/buster-fast-bench/5730-opencode
cd $D || exit 1
base=6929515dc457669039e04b570f79136a865a4154
mkdir -p variants
mk() {
    local name=$1 source=$2 threshold=${3:-}
    mkdir -p variants/$name/buster/compiler
    if [ -n "$threshold" ]; then
        git -C tree show $source:src/buster/compiler/inflate.c | sed "s/^#define BUSTER_INFLATE_STEP_FROM .*/#define BUSTER_INFLATE_STEP_FROM $threshold/" > variants/$name/buster/compiler/inflate.c
    else
        git -C tree show $source:src/buster/compiler/inflate.c > variants/$name/buster/compiler/inflate.c
    fi
    grep -n "define BUSTER_INFLATE_STEP_FROM" variants/$name/buster/compiler/inflate.c
}
mk base $base 1024
for t in "$@"; do mk "t$t" $base $t; done
