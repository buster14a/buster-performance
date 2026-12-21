#!/bin/bash
# One hold: buster's Release build, the 9700X job's toolchain, in the cloned tree.
set -u
D=$HOME/buster-fast-bench/inflate-census-claude
cd $D/tree || exit 1
git rev-parse HEAD
time ./build.sh --config Release
echo "build exit $?"
ls -la build/compiler
sha256sum build/compiler
