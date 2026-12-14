#!/bin/bash
# Build Release for znver5 at the tree's commit, and fetch the frozen corpus.
set -euo pipefail
D=~/buster-fast-bench/3743-opencode-gbs
cd $D/buster
export EXCLUSIVE_OWNER=opencode-fable-3743-research EXCLUSIVE_TITLE="one-thread GB/s research on main 86ddcaf3b" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
export BUSTER_HOST_ARCH=znver5
if [ ! -d $D/corpus/sqlite ]; then BUSTER_CI_CACHE=$HOME/.cache/buster/ci bash tools/ci/fetch-corpus.sh $D/corpus; fi
~/buster-fast-bench/exclusive.sh ./build.sh --config Release
ls -la build/compiler
echo BUILD-DONE
