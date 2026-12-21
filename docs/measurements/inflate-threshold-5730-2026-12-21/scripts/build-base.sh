#!/bin/bash
set -u
D=$HOME/buster-fast-bench/5730-opencode
cd $D/tree || exit 1
git rev-parse HEAD
time ./build.sh --config Release
status=$?
echo "build exit $status"
ls -la build/compiler
sha256sum build/compiler
exit $status
